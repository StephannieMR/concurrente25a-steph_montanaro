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

/**
 * @brief Función para calcular cada paso de simulación usando OpenMP
 * @param current Matriz del estado actual de la simulación
 * @param next Matriz del siguiente estado de la simulación
 * @param config Configuración de la simulación
 * @return true si se alcanzó el equilibrio, false si no
 * 
 * Esta función remplaza a thread_simulation_step, a parallel_simulation_step y
 * a distribute_workload, pues de esto ya se encarga OpenMP.
 */
bool openmp_simulation_step(Matrix* current, Matrix* next,
    SimulationConfig* config) {

    double dt_alpha_over_h2 = config->time_step_duration *
                            config->thermal_diffusivity /
                            (config->cell_dimensions * config->cell_dimensions);
    double equilibrium_sensitivity = config->equilibrium_sensitivity;

    // Variable compartida para verificar equilibrio global
    bool global_equilibrium = true;

    // Establecer cuántos hilso a usar, viene de los argumentos
    omp_set_num_threads(config->num_threads);

    // Se usa un parallel for para dividir el bucle entre multiples hilos, es
    // especialmente util porque desde un inicio era un ciclo por contador,
    // sin embargo se siguen creando y destruyendo hilos en cada iteracion
    // Cada hilo procesa los calculos de un subconjunto de filas de la matriz,
    // el schedule(static) divide las filas de la misma manera que se hacia
    // anteriormente (mapeo por bloque)
    #pragma omp parallel for schedule(static)
    for (unsigned long i = 1; i < current->rows - 1; i++) {
        // Cada hilo determina si en su seccion de matriz se alcanza el
        // equilibrio local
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
            // Es una variable compartida, por lo que se usa una sección crítica
            // para evitar condiciones de carrera
            // Si un solo hilo detecta que no hay equilibrio, se marca el global
            // como falso, y se continua el procesamiento
            #pragma omp critical
            {
                global_equilibrium = false;
            }
        }
    }
    return global_equilibrium;
}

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
 * @brief Bucle principal de simulación
 * @param current_state Puntero a matriz estado actual
 * @param next_state Puntero a matriz siguiente estado
 * @param config Configuración de simulación
 * @param result Resultados de simulación
 * 
 * Ejecuta iteraciones hasta alcanzar equilibrio térmico o máximo de iteraciones.
 */
void run_simulation_loop(Matrix** current_state, Matrix** next_state,
    SimulationConfig* config, SimulationResult* result) {
    // Inicializar contador de estados
    result->states_k = 0;
    Matrix* temp;
    // Bucle principal de simulación
    while (true) {
        // Ejecutar un paso de simulación con OpenMP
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
