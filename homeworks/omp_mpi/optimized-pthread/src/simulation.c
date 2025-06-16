// Copyright <2025> <Stephannie Montanaro>
// NOLINT(build/include_what_you_use)

/**
 * @file simulation.c
 * @brief Implementación de la lógica de simulación térmica.
 * @details Este archivo contiene la implementación de funciones para realizar
 * simulaciones térmicas 2D utilizando matrices para representar el estado
 * térmico.
 * 
 * @see simulation.h para las declaraciones de funciones y documentación.
 */

#define _POSIX_C_SOURCE 200112L
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include "file_reader.h"
#include "simulation.h"

// Funcion para inicia una matriz extra para guardar k+1
Matrix* initialize_matrix(unsigned long rows, unsigned long cols) {
    /**
     * @note La memoria se asigna dinámicamente para las filas y columnas de la
     * matriz.
     */
    Matrix* matrixk1 = (Matrix*)malloc(sizeof(Matrix));
    if (!matrixk1) {
        return NULL;
    }

    // Misma cantidad de filas y comunas que la anterior
    matrixk1->rows = rows;
    matrixk1->cols = cols;
    /**
     * @warning Si la asignación de memoria para las filas o columnas falla,
     * se libera y se devuelve NULL.
     */
    // Asignar memoria para las filas
    matrixk1->data = (double**)calloc(rows, sizeof(double*));
    // Si no se pudo guardar memoria
    if (!matrixk1->data) {
        free(matrixk1);
        return NULL;
    }

    // Guardar memoria para las columnas de cada fila
    for (unsigned long i = 0; i < rows; i++) {
        matrixk1->data[i] = (double*)calloc(cols, sizeof(double));
        // Si no se pudo guardar memoria
        if (!matrixk1->data[i]) {
            // Liberar memoria ya guardada
            for (unsigned long j = 0; j < i; j++) {
                free(matrixk1->data[j]);
            }
            free(matrixk1->data);
            free(matrixk1);
            return NULL;
        }
    }
    return matrixk1;
}

bool openmp_simulation_step(Matrix* current, Matrix* next,
    SimulationConfig* config) {

    // TODO: pasarlo para que solo se calcule una vez por simulacion
    // (optimizacion serial)
    double dt_alpha_over_h2 = config->time_step_duration *
                              config->thermal_diffusivity /
                              (config->cell_dimensions * config->cell_dimensions);
    double equilibrium_sensitivity = config->equilibrium_sensitivity;

    // Variable compartida para verificar equilibrio global
    bool global_equilibrium = true;

    // Establecer el número de hilos para OpenMP
    omp_set_num_threads(config->num_threads);
    
    #pragma omp parallel for schedule(static)
    for (unsigned long i = 1; i < current->rows - 1; i++) {
        bool local_equilibrium = true;
        for (unsigned long j = 1; j < current->cols - 1; j++) {
            // Aplicar la fórmula de transferencia de calor
            double new_temp = current->data[i][j] + dt_alpha_over_h2 * (
                current->data[i-1][j] +    // Celda de arriba
                current->data[i][j+1] +    // Celda de la derecha
                current->data[i+1][j] +    // Celda de abajo
                current->data[i][j-1] -    // Celda de la izquierda
                4 * current->data[i][j]);  // Celda actual por 4 vecinas

            // Verificar si hay cambio significativo (no equilibrio)
            if (fabs(new_temp - current->data[i][j]) >
            equilibrium_sensitivity) {
                local_equilibrium = false;
            }
            // Actualizar la temperatura en la matriz siguiente
            next->data[i][j] = new_temp;
        }
        // Actualizar equilibrio global de forma thread-safe
        if (!local_equilibrium) {
            #pragma omp critical
            {
                global_equilibrium = false;
            }
        }
    }
    return global_equilibrium;
}

/**
 * @brief Función ejecutada por cada hilo para calcular un paso de simulación
 * @param arg Argumentos del hilo (ThreadArgs*)
 * @return NULL
 * 
 * Esta función calcula la temperatura para un rango de filas asignado, usa
 * la ecuación de difusión térmica y verifica el equilibrio local.
 */
// TODO: Cambiar a OpenMP
/* void* thread_simulation_step(void* arg) {
    ThreadArgs* thread_data = (ThreadArgs*)arg;
    SharedThreadData* shared = thread_data->shared;

    // Parámetros de la simulación
    double equilibrium_sensitivity = shared->config->equilibrium_sensitivity;
    double dt_alpha_over_h2 = shared->dt_alpha_over_h2;

    // Asegurar que las filas estén dentro de los límites válidos (sin bordes)
    unsigned int start = (thread_data->start_row == 0) ? 1 :
    thread_data->start_row;
    unsigned int end = (thread_data->end_row >= shared->current->rows - 1) ?
                       shared->current->rows - 1 : thread_data->end_row;

    // Asumir que hay equilibrio hasta encontrar lo contrario
    thread_data->local_equilibrium = true;

     // Procesar el rango de filas asignado
     for (unsigned int i = start; i < end; i++) {
        for (unsigned long j = 1; j < shared->current->cols - 1; j++) {
            // Aplicar la fórmula de transferencia de calor
            double new_temp = shared->current->data[i][j] + dt_alpha_over_h2 * (
                shared->current->data[i-1][j] +    // Celda de arriba
                shared->current->data[i][j+1] +    // Celda de la derecha
                shared->current->data[i+1][j] +    // Celda de abajo
                shared->current->data[i][j-1] -    // Celda de la izquierda
                4 * shared->current->data[i][j]);  // Celda actual por 4 vecinas
            // Verificar si hay cambio significativo (no equilibrio)
            if (fabs(new_temp - shared->current->data[i][j]) >
            equilibrium_sensitivity) {
                thread_data->local_equilibrium = false;
            }
            // Actualizar la temperatura en la matriz siguiente
            shared->next->data[i][j] = new_temp;
        }
    }
    // Señalizar que este hilo ha terminado su trabajo
    pthread_barrier_wait(shared->barrier);
    return NULL;
}*/

// Funcion para guardar la matriz resultante en formato plate###-k.bin
bool save_result_matrix(const char* directory,
    const char* initial_plate_filename, unsigned long equilibrium_state,
    Matrix* plate) {
    /** @note El archivo se guarda en formato binario. */
    char basename[256] = {0};
    char filename[512] = {0};

    strncpy(basename, initial_plate_filename, sizeof(basename) - 1);
    char* extension = strstr(basename, ".bin");
    if (extension) {
        *extension = '\0';  // Eliminar la extensión .bin
    }

    // Crear el nombre del archivo con el formato nombreBase-k.bin
    snprintf(filename, sizeof(filename), "%s-%lu.bin", basename,
    equilibrium_state);
    char filepath[1024];
    snprintf(filepath, sizeof(filepath), "%s/%s", directory, filename);
    FILE* file = fopen(filepath, "wb");
    if (!file) {
        fprintf(stderr, "Error al abrir el archivo para escritura: %s\n",
            filepath);
        return false;
    }
    // Escribir R y C como los primeros 16 bytes
    if (fwrite(&plate->rows, sizeof(unsigned long), 1, file) != 1 ||
        fwrite(&plate->cols, sizeof(unsigned long), 1, file) != 1) {
        fprintf(stderr, "Error al escribir las dimensiones en el archivo\n");
        fclose(file);
        return false;
    }
    // Escribir los datos de la matriz
    for (unsigned long i = 0; i < plate->rows; i++) {
        if (fwrite(plate->data[i], sizeof(double), plate->cols, file) !=
            plate->cols) {
            fprintf(stderr, "Error al escribir la fila %lu de la matriz\n", i);
            fclose(file);
            return false;
        }
    }
    fclose(file);
    printf("Archivo de equilibrio guardado como: %s\n", filename);
    return true;
}

// Función para copiar una matriz a otra
void copy_matrix(Matrix* dest, Matrix* src) {
    /**
     * @note Esta función asume que las matrices de destino y origen tienen las
     * mismas dimensiones.
     */
    for (unsigned long i = 0; i < src->rows; i++) {
        for (unsigned long j = 0; j < src->cols; j++) {
            dest->data[i][j] = src->data[i][j];
        }
    }
}

/**
 * @brief Carga la placa inicial desde archivo
 * @param config Configuración de la simulación
 * @param data_directory Directorio con los datos
 * @param result Estructura para resultados/errores
 * @return Matriz cargada o NULL en caso de error
 * 
 * @note Si falla, result->error_message contendrá el mensaje de error
 */
Matrix* load_initial_plate(SimulationConfig* config,
    const char* data_directory, SimulationResult* result) {
    // Leer la matriz inicial
    Matrix initial_plate;
    if (!read_matrix_file(data_directory, config->initial_plate_filename,
        &initial_plate)) {
        snprintf(result->error_message, sizeof(result->error_message),
        "Error al leer el archivo de matriz inicial: %s",
        config->initial_plate_filename);
        return NULL;
    }
    // Crear una matriz para el resultado
    Matrix* plate_matrix = initialize_matrix(initial_plate.rows,
        initial_plate.cols);
    if (!plate_matrix) {
        snprintf(result->error_message, sizeof(result->error_message),
        "Error al asignar memoria para la matriz");
        // Liberar la matriz inicial
        for (unsigned long i = 0; i < initial_plate.rows; i++) {
            free(initial_plate.data[i]);
        }
        free(initial_plate.data);
        return NULL;
    }
    // Copiar la matriz inicial al estado actual
    copy_matrix(plate_matrix, &initial_plate);

    // Liberar la matriz temporal
    for (unsigned long i = 0; i < initial_plate.rows; i++) {
        free(initial_plate.data[i]);
    }
    free(initial_plate.data);
    return plate_matrix;
}

/**
 * @brief Inicializa las matrices para la simulación
 * @param initial_matrix Matriz inicial
 * @param current_state Puntero para matriz estado actual
 * @param next_state Puntero para matriz siguiente estado
 * @param result Estructura para resultados/errores
 * @return true si éxito, false en caso de error
 */
bool initialize_simulation_matrices(Matrix* initial_matrix,
    Matrix** current_state, Matrix** next_state, SimulationResult* result) {
    // Crear matrices para el estado actual y el siguiente
    *current_state = initialize_matrix(initial_matrix->rows,
        initial_matrix->cols);
    *next_state = initialize_matrix(initial_matrix->rows,
        initial_matrix->cols);
    if (!(*current_state) || !(*next_state)) {
        snprintf(result->error_message, sizeof(result->error_message),
        "Error al asignar memoria para las matrices de la simulación");
        // Liberar memoria en caso de error
        if (*current_state) free_matrix(*current_state);
        if (*next_state) free_matrix(*next_state);
        return false;
    }
    // Copiar la matriz inicial a los estados
    copy_matrix(*current_state, initial_matrix);
    copy_matrix(*next_state, initial_matrix);
    return true;
}

/**
 * @brief Distribuye el trabajo entre hilos
 * @param num_threads Número de hilos
 * @param matrix_rows Filas totales de la matriz
 * @param thread_args Arreglo de argumentos para hilos
 * 
 * Divide las filas de la matriz entre los hilos disponibles, distribuyendo
 * equitativamente la carga de trabajo.
 */
// TODO: Eliminarlo, OpenMP se encarga de la distribución
/* void distribute_workload(int num_threads, unsigned long matrix_rows,
    ThreadArgs* thread_args) {
    // Calcular cuantas filas procesa cada hilo
    unsigned int base_rows_per_thread = matrix_rows / num_threads;
    unsigned int remainder = matrix_rows % num_threads;
    unsigned int current_row = 0;
    for (int i = 0; i < num_threads; i++) {
        thread_args[i].start_row = current_row;
        // Distribuir el remainder para equilibrar la carga
        unsigned int rows_for_this_thread = base_rows_per_thread;
        if (i < (int) remainder) {
            rows_for_this_thread++;
        }
        current_row += rows_for_this_thread;
        thread_args[i].end_row = current_row;
        thread_args[i].thread_id = i;
        thread_args[i].local_equilibrium = true;
    }
}*/

/**
 * @brief Ejecuta un paso completo de simulación en paralelo
 * @param current_state Matriz estado actual
 * @param next_state Matriz siguiente estado
 * @param config Configuración de simulación
 * @param thread_args Argumentos para hilos
 * @param threads Arreglo de identificadores de hilos
 * @param barrier Barrera de sincronización
 * @param num_threads Número de hilos
 * @return true si se alcanzó equilibrio, false si no
 */
// TODO: Eliminar lo de pthreads y cambiarlo a OpenMP
/* bool parallel_simulation_step(Matrix* current_state, Matrix* next_state,
    SimulationConfig* config, ThreadArgs* thread_args, pthread_t* threads,
    pthread_barrier_t* barrier, int num_threads) {
    // Preparar datos compartidos para esta iteración
    SharedThreadData* shared_data = malloc(sizeof(SharedThreadData));
    shared_data->dt_alpha_over_h2 = config->time_step_duration *
                            config->thermal_diffusivity /
                            (config->cell_dimensions * config->cell_dimensions);
    shared_data->current = current_state;
    shared_data->next = next_state;
    shared_data->config = config;
    shared_data->barrier = barrier;
    // Asumir equilibrio hasta que se demuestre lo contrario
    bool equilibrium_reached = true;
    shared_data->global_equilibrium = &equilibrium_reached;
    // Configurar argumentos para cada hilo
    for (int i = 0; i < num_threads; i++) {
        thread_args[i].shared = shared_data;
    }
    // Lanzar los hilos
    for (int i = 0; i < num_threads; i++) {
        if (pthread_create(&threads[i], NULL, thread_simulation_step,
            &thread_args[i]) != 0) {
            // Manejar error de creación de hilos
            fprintf(stderr, "Error creating thread %d\n", i);
            // Limpiar hilos ya creados
            for (int j = 0; j < i; j++) {
                pthread_cancel(threads[j]);
                pthread_join(threads[j], NULL);
            }
            return false;
        }
    }
    // Esperar a que todos los hilos terminen
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }
    for (int i = 0; i < num_threads; i++) {
        if (!thread_args[i].local_equilibrium) {
            equilibrium_reached = false;
            break;
        }
    }
    free(shared_data);
    return equilibrium_reached;
} */

/**
 * @brief Bucle principal de simulación
 * @param current_state Puntero a matriz estado actual
 * @param next_state Puntero a matriz siguiente estado
 * @param config Configuración de simulación
 * @param result Resultados de simulación
 * 
 * Ejecuta iteraciones hasta alcanzar equilibrio térmico o máximo de iteraciones.
 */
// TODO: Eliminar lo de pthreads y cambiarlo a OpenMP
void run_simulation_loop(Matrix** current_state, Matrix** next_state,
    SimulationConfig* config, SimulationResult* result) {
    
    // Inicializar contador de estados
    result->states_k = 0;
    Matrix* temp;
    // Bucle principal de simulación
    while (true) {
        // Ejecutar un paso de simulación en paralelo
        bool equilibrium = openmp_simulation_step(*current_state, *next_state,
            config);

        // Intercambiar las matrices de estado
        temp = *current_state;
        *current_state = *next_state;
        *next_state = temp;
        // Incrementar contador de iteraciones
        result->states_k++;
        // Verificar si se alcanzó el equilibrio
        if (equilibrium) {
            result->equilibrium = true;
            break;
        }
    }
}

SimulationResult run_simulation(SimulationConfig* config,
    const char* data_directory) {
    // Inicializar el resultado
    SimulationResult result;
    result.equilibrium = false;
    result.states_k = 0;
    result.final_state = NULL;
    result.error_message[0] = '\0';
    // Cargar la matriz inicial
    Matrix* initial_plate = load_initial_plate(config, data_directory, &result);
    if (!initial_plate) {
        return result;  // Error ya establecido en load_initial_plate
    }
    // Inicializar matrices de estado
    Matrix *current_state = NULL, *next_state = NULL;
    if (!initialize_simulation_matrices(initial_plate, &current_state,
        &next_state, &result)) {
        // Liberar la matriz inicial
        free_matrix(initial_plate);
        return result;  // Error en initialize_simulation_matrices
    }
    // Ya no necesitamos la matriz inicial
    free_matrix(initial_plate);
    // Ejecutar el bucle principal de simulación
    run_simulation_loop(&current_state, &next_state, config, &result);
    // Procesar los resultados
    if (result.equilibrium) {
        // Guardar una copia de la matriz resultante
        result.final_state = initialize_matrix(current_state->rows,
            current_state->cols);
        if (result.final_state) {
            copy_matrix(result.final_state, current_state);
        } else {
            snprintf(result.error_message, sizeof(result.error_message),
            "Error al asignar memoria para la matriz de resultado final");
            result.equilibrium = false;
        }
    } else {
        snprintf(result.error_message, sizeof(result.error_message),
        "No se alcanzó el equilibrio después de %d iteraciones",
        result.states_k);
    }
    // Liberar memoria
    free_matrix(current_state);
    free_matrix(next_state);
    return result;
}
