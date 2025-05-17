// Copyright <2025> <Stephannie Montanaro>
// NOLINT(build/include_what_you_use)

/**
 * @file main.c
 * @brief Función principal para ejecutar el programa de simulacion de calor.
 * @details Este archivo contiene la función main que es responsable de
 * gestionar la ejecución de simulaciones basadas en configuraciones
 * especificadas en un archivo de trabajo. 
 * La función también maneja la creación de un directorio de salida,la lectura
 * de archivos de entrada y la generación de un reporte en formato TSV.
 * 
 * @see simulation.h para las funciones de simulación utilizadas.
 */

#define _POSIX_C_SOURCE 200112L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "file_reader.h"
#include "simulation.h"
#include "report.h"

/**
 * @brief Estructura para almacenar los parámetros del programa
 */
typedef struct {
    char* job_filename;         // Nombre del archivo de trabajo
    char* data_directory;       // Directorio de datos de entrada
    const char* output_dir;     // Directorio de salida
    int num_threads;            // Número de hilos a utilizar
} ProgramParams;

/**
 * @brief Inicializa y verifica los parámetros del programa
 * @param argc Número de argumentos
 * @param argv Argumentos de línea de comandos
 * @param params Estructura donde se almacenarán los parámetros
 * @return 0 si los parámetros son válidos, -1 en caso contrario
 */
int initialize_params(int argc, char *argv[], ProgramParams* params);

/**
 * @brief Carga las configuraciones de simulación desde el archivo de trabajo
 * @param params Parámetros del programa
 * @param set Conjunto de simulaciones donde se cargarán las configuraciones
 * @return Número de simulaciones cargadas, 0 en caso de error
 */
int load_simulations(ProgramParams* params, SimulationSet* set);

/**
 * @brief Ejecuta las simulaciones configuradas
 * @param params Parámetros del programa
 * @param set Conjunto de simulaciones a ejecutar
 * @param num_simulations Número de simulaciones
 * @param equilibrium_states Array donde se almacenarán los estados de equilibrio
 * @return 0 si las simulaciones se ejecutan correctamente, -1 en caso de error
 */
int run_simulations(ProgramParams* params, SimulationSet* set,
    int num_simulations, int* equilibrium_states);

/**
 * @brief Genera el reporte de las simulaciones
 * @param params Parámetros del programa
 * @param set Conjunto de simulaciones
 * @param num_simulations Número de simulaciones
 * @param equilibrium_states Estados de equilibrio de las simulaciones
 * @return 0 si el reporte se genera correctamente, -1 en caso de error
 */
int generate_simulation_report(ProgramParams* params, SimulationSet* set,
    int num_simulations, int* equilibrium_states);

/**
 * @brief Función principal que gestiona la ejecución de simulaciones y la
 * generación de un reporte.
 * @details Esta función coordina la ejecución del programa llamando a funciones
 * modulares para inicializar parámetros, cargar simulaciones, ejecutarlas y
 * generar un reporte.
 * @param argc Número de argumentos pasados al programa.
 * @param argv Arreglo de cadenas de caracteres con los argumentos del programa,
 * donde:
 *             - argv[1] es el archivo de trabajo que contiene las
 *               configuraciones de las simulaciones,
 *             - argv[2] es el directorio de los datos de entrada,
 *             - argv[3] es el número de hilos a utilizar.
 * @return EXIT_SUCCESS si el programa se ejecuta correctamente, o EXIT_FAILURE
 * si ocurre un error.
 */
// make run ARGS="job001.txt jobs"
int main(int argc, char *argv[]) {
    ProgramParams params;
    // Inicializar y verificar parámetros
    if (initialize_params(argc, argv, &params) != 0) {
        return EXIT_FAILURE;
    }
    // Estructura para almacenar las simulaciones
    SimulationSet set;
    // Cargar simulaciones desde el archivo de trabajo
    int num_simulations = load_simulations(&params, &set);
    if (num_simulations == 0) {
        return EXIT_FAILURE;
    }
    // Asignar memoria para los estados de equilibrio
    int* equilibrium_states = (int*)malloc(num_simulations * sizeof(int));
    if (!equilibrium_states) {
        fprintf(stderr,
            "Error: No se pudo asignar memoria para equilibrium_states\n");
        free_simulation_set(&set);
        return EXIT_FAILURE;
    }
    // Ejecutar las simulaciones
    if (run_simulations(&params, &set, num_simulations, equilibrium_states)
        != 0) {
        free_simulation_set(&set);
        free(equilibrium_states);
        return EXIT_FAILURE;
    }
    // Generar el reporte
    generate_simulation_report(&params, &set, num_simulations,
        equilibrium_states);
    // Liberar memoria
    free_simulation_set(&set);
    free(equilibrium_states);
    return EXIT_SUCCESS;
}

int initialize_params(int argc, char *argv[], ProgramParams* params) {
    // Verificar que se pasen al menos los argumentos requeridos
    if (argc != 3 && argc != 4) {
        fprintf(stderr,
            "Uso: %s <archivo_trabajo> <directorio_datos> [num_hilos]\n",
            argv[0]);
        fprintf(stderr,
            "     Si no se especifica num_hilos, se usa la cant. de CPU's.\n");
        return -1;
    }

    // Obtener los parametros
    params->job_filename = argv[1];
    params->data_directory = argv[2];
    params->output_dir = "./output";
    // Detectar el numero de procesadores disponibles
    int available_cpus = sysconf(_SC_NPROCESSORS_ONLN);
    if (available_cpus <= 0) {
        // Si no se puede determinar, usa 4 hilos por defecto
        available_cpus = 4;
        printf("No se pudo determinar el número de procesadores."
            "Usando %d como valor predeterminado.\n", available_cpus);
    }
    // Determinar el numero de hilos a utilizar
    if (argc == 3) {
        // Si no se especifico num_hilos, usar todos la cant. de CPU´s
        params->num_threads = available_cpus;
        printf("Usando %d hilos (número de CPUs disponibles).\n",
            params->num_threads);
    } else {
        // Si se especifico num_hilos, verificar y establecer
        char* endptr;
        int user_threads = (int)strtol(argv[3], &endptr, 10);
        // Verificar que el numero de hilos sea valido
        if (*endptr != '\0' || user_threads <= 0) {
            fprintf(stderr, "Error:"
                "El número de hilos debe ser entero positivo.\n");
            return -1;
        }
        // Advertir si el numero de hilos es mayor que los CPUs disponibles
        if (user_threads > available_cpus) {
            printf("Advertencia: El número de hilos (%d) es mayor que el número"
                " de CPUs disponibles (%d).\n", user_threads, available_cpus);
            printf("Esto podría no mejorar el rendimiento y podría sobrecargar"
                "el sistema.\n");
        }
        params->num_threads = user_threads;
        printf("Usando %d hilos.\n",
            params->num_threads);
    }
    // Asegurar que el directorio de salida existe
    if (ensure_directory_exists(params->output_dir) != 0) {
        fprintf(stderr, "Error: No se pudo crear el directorio de salida %s\n",
            params->output_dir);
        return -1;
    }
    return 0;
}

int load_simulations(ProgramParams* params, SimulationSet* set) {
    // Leer el archivo de trabajo
    int num_simulations = read_job_file(params->data_directory,
        params->job_filename, set);
    if (num_simulations == 0) {
        fprintf(stderr, "Error al leer el archivo de trabajo\n");
        return 0;
    }
    // Imprimir información sobre las simulaciones cargadas
    printf("Numero total de simulaciones: %d\n\n", num_simulations);
    for (int i = 0; i < num_simulations; i++) {
        SimulationConfig* config = &set->simulations[i];
        config->num_threads = params->num_threads;
        printf("Simulacion %d:\n", i + 1);
        printf("  Archivo de lamina inicial: %s\n",
            config->initial_plate_filename);
        printf("  Duracion de cada etapa (t): %.2f segundos\n",
            config->time_step_duration);
        printf("  Difusividad termica (a): %.2f m²/s\n",
            config->thermal_diffusivity);
        printf("  Dimensiones de celdas (h): %.2f m\n",
            config->cell_dimensions);
        printf("  Sensibilidad de equilibrio (e): %.2f\n\n",
            config->equilibrium_sensitivity);
        // Imprimir información de la matriz inicial, solo para pruebas
        Matrix plate;
        if (read_matrix_file(params->data_directory,
            config->initial_plate_filename, &plate)) {
            print_matrix_info(&plate);
            // print_matrix(&plate);
            printf("\n");
            // Liberar la memoria de la matriz
            for (unsigned long j = 0; j < plate.rows; j++) {
                free(plate.data[j]);
            }
            free(plate.data);
        }
    }
    return num_simulations;
}

int run_simulations(ProgramParams* params, SimulationSet* set,
    int num_simulations, int* equilibrium_states) {
    // Inicializar con valores negativos por si falla
    for (int i = 0; i < num_simulations; i++) {
        equilibrium_states[i] = -1;
    }
    printf("Ejecutando simulaciones con %d hilos...\n\n", params->num_threads);
    // Aqui va la parte con hilos
    // Por ahora, sigue serial
    for (int i = 0; i < num_simulations; i++) {
        SimulationConfig* config = &set->simulations[i];
        // Ejecutar la simulacion
        printf("Ejecutando simulación %d...\n", i + 1);
        SimulationResult result = run_simulation(config,
            params->data_directory);
        // Mostrar resultados
        if (result.equilibrium) {
            printf("Simulación %d completada con éxito:\n", i + 1);
            printf("  Estados antes de llegar al equilibrio: %u\n",
                result.states_k);
            if (result.final_state) {
                // Guardar el estado final en un archivo binario
                if (save_result_matrix(params->output_dir,
                        config->initial_plate_filename,
                        result.states_k, result.final_state)) {
                    printf("Matriz de equilibrio guardada correctamente.\n");
                    // Cantidad de estados antes del equilibrio
                    equilibrium_states[i] = (int)result.states_k;
                } else {
                    printf("Error al guardar la matriz de equilibrio.\n");
                }
                free_matrix(result.final_state);
            }
        } else {
            printf("Error en la simulación %d: %s\n", i + 1,
                result.error_message);
        }
        printf("\n");
    }
    return 0;
}

int generate_simulation_report(ProgramParams* params, SimulationSet* set,
                             int num_simulations, int* equilibrium_states) {
    // Extraer el numero de trabajo del nombre del archivo (job001.txt -> 1)
    int job_number = 0;
    if (sscanf(params->job_filename, "job%d.txt", &job_number) != 1) {
        // Si no se puede extraer el numero, se toma 0
        job_number = 0;
    }
    // Generar el reporte tsv
    if (generate_report(job_number, set, num_simulations,
        equilibrium_states, params->output_dir) == 0) {
        printf("Reporte generado correctamente.\n");
        return 0;
    } else {
        printf("Error al generar el reporte.\n");
        return -1;
    }
}
