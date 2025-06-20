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
#include <omp.h>
#include <mpi.h>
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

// Para el paso de mensajes entre procesos es necesario Tags que identifiquen,
// por lo que para simplicidad se definen aquí
typedef enum {
    // Los agregare mientras los vaya necesitando
    TAG_WORK_REQUEST = 1,       // Worker solicita trabajo
    TAG_WORK_ASSIGNMENT = 2,    // Master asigna simulación
    TAG_NO_MORE_WORK = 3,       // Master indica fin de trabajo
    TAG_WORK_RESULT = 4,        // Worker envía resultado de simulación
    TAG_FINISH = 5,             // Master indica a los workers que terminen
} MPITags;

// Estrucutra para guardar el resultado de la simulacion en el maestro
typedef struct {
    int simulation_id;
    int equilibrium_states;  // -1 si falló
    int success;
} MPISimulationResult;

/**
 * @brief Inicializa y verifica los parámetros del programa
 * @param argc Número de argumentos
 * @param argv Argumentos de línea de comandos
 * @param params Estructura donde se almacenarán los parámetros
 * @return 0 si los parámetros son válidos, -1 en caso contrario
 */
int initialize_params(int argc, char *argv[], ProgramParams* params, int rank);

/**
 * @brief Carga las configuraciones de simulación desde el archivo de trabajo
 * @param params Parámetros del programa
 * @param set Conjunto de simulaciones donde se cargarán las configuraciones
 * @return Número de simulaciones cargadas, 0 en caso de error
 */
int load_simulations(ProgramParams* params, SimulationSet* set);

void create_mpi_types(MPI_Datatype* mpi_config_type, MPI_Datatype* mpi_result_type);

int master_process(SimulationSet* set, int size, int* equilibrium_states);

int worker_process(ProgramParams* params, int rank);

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
int generate_simulation_report(ProgramParams* params, SimulationSet* set, int* equilibrium_states);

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
    // Inicializar pero que aguante hilos
    int provided;
    MPI_Init_thread(&argc, &argv, MPI_THREAD_FUNNELED, &provided);

    if (provided < MPI_THREAD_FUNNELED) {
        fprintf(stderr, "Error: El nivel de soporte de hilos MPI requerido no está disponible\n");
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
    }

    // Identificar el proceso maestro y saber el número total de procesos
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    // Al menos 2 procesos son necesarios
    if (size < 2) {
        if (rank == 0) {
            fprintf(stderr, "Error: Se requieren al menos 2 procesos MPI (1 maestro + 1 worker)\n");
        }
        MPI_Finalize();
        return EXIT_FAILURE;
    }

    ProgramParams params;
    // Inicializar y verificar parámetros
    if (initialize_params(argc, argv, &params, rank) != 0) {
        MPI_Finalize();
        return EXIT_FAILURE;
    }

    int result = EXIT_SUCCESS;

    if (rank == 0) {
        // Estructura para almacenar las simulaciones
        SimulationSet set;

        // Cargar simulaciones desde el archivo de trabajo
        int num_simulations = load_simulations(&params, &set);
        if (num_simulations == 0) {
            fprintf(stderr, "Error al leer el archivo de trabajo\n");
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        }

        // Configurar número de hilos para cada simulación
        for (int i = 0; i < num_simulations; i++) {
            set.simulations[i].num_threads = params.num_threads;
        }

        printf("Proceso maestro: Distribuyendo %d simulaciones entre %d workers...\n\n", 
               num_simulations, size - 1);

        // Asignar memoria para los estados de equilibrio
        int* equilibrium_states = (int*)malloc(num_simulations * sizeof(int));
        if (!equilibrium_states) {
            fprintf(stderr, "Error al asignar memoria para resultados\n");
            free_simulation_set(&set);
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        }

        // Inicializar resultados con -1 (error)
        for (int i = 0; i < num_simulations; i++) {
            equilibrium_states[i] = -1;
        }

        // Ejecutar como maestro
        if (master_process(&set, size, equilibrium_states) != 0) {
            result = EXIT_FAILURE;
        } else {
            // Generar reporte
            generate_simulation_report(&params, &set, equilibrium_states);
            printf("Todas las simulaciones completadas exitosamente.\n");
        }

        free(equilibrium_states);
        free_simulation_set(&set);

    } else {
        // Procesos worker
        if (worker_process(&params, rank) != 0) {
            result = EXIT_FAILURE;
        }
    }

    MPI_Finalize();
    return result;
}

int initialize_params(int argc, char *argv[], ProgramParams* params, int rank) {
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

    if (rank == 0) {
        printf(" %d hilos OpenMP por proceso MPI\n", params->num_threads);
        // Asegurar que el directorio de salida existe
        if (ensure_directory_exists(params->output_dir) != 0) {
            fprintf(stderr, "Error: No se pudo crear el directorio de salida %s\n",
                params->output_dir);
            return -1;
        }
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
    /*printf("Numero total de simulaciones: %d\n\n", num_simulations);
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
    } */
    return num_simulations;
}

void create_mpi_types(MPI_Datatype* mpi_config_type, MPI_Datatype* mpi_result_type) {
    // CONFIGURACION DE SIMULACION
    // Arreglo para definir cuántos elementos tiene cada bloque
    int config_block_lengths[] = {256, 1, 1, 1, 1, 1, 1};
    // Desplazamientos en bytes de cada campo en la estructura
    MPI_Aint config_displacements[7];
    // Los tipos de datos de cada campo en la estructura, basados en la estructura
    MPI_Datatype config_types[] = {MPI_CHAR, MPI_DOUBLE, MPI_DOUBLE, MPI_DOUBLE, 
                                   MPI_DOUBLE, MPI_UNSIGNED, MPI_INT};
    // Configurar la esturctura con los desplazamientos
    SimulationConfig temp_config = {0};
    MPI_Get_address(&temp_config.initial_plate_filename, &config_displacements[0]);
    MPI_Get_address(&temp_config.time_step_duration, &config_displacements[1]);
    MPI_Get_address(&temp_config.thermal_diffusivity, &config_displacements[2]);
    MPI_Get_address(&temp_config.cell_dimensions, &config_displacements[3]);
    MPI_Get_address(&temp_config.equilibrium_sensitivity, &config_displacements[4]);
    MPI_Get_address(&temp_config.num_threads, &config_displacements[5]);
    MPI_Get_address(&temp_config.simulation_id, &config_displacements[6]);
    
    // Ajustar para que el primer campo quede en 0 y los demas con el relativo
    for (int i = 6; i >= 0; i--) {
        config_displacements[i] -= config_displacements[0];
    }
    
    MPI_Type_create_struct(7, config_block_lengths, config_displacements, config_types, mpi_config_type);
    MPI_Type_commit(mpi_config_type);

    // CONFIGURACION PARA EL RESULTADO
    // Para esta decidi crear una nueva estructura en lugar de usar la existente en simulacion,
    // ya que no es necesario enviar la matriz final, solo el id de la simulacion y los estados
    
    // Mismo procedimiento que antes, pero con menos campo
    int result_block_lengths[] = {1, 1, 1};
    MPI_Aint result_displacements[3];
    MPI_Datatype result_types[] = {MPI_INT, MPI_INT, MPI_INT};
    
    MPISimulationResult temp_result;
    MPI_Get_address(&temp_result.simulation_id, &result_displacements[0]);
    MPI_Get_address(&temp_result.equilibrium_states, &result_displacements[1]);
    MPI_Get_address(&temp_result.success, &result_displacements[2]);
    
    for (int i = 2; i >= 0; i--) {
        result_displacements[i] -= result_displacements[0];
    }
    
    MPI_Type_create_struct(3, result_block_lengths, result_displacements, result_types, mpi_result_type);
    MPI_Type_commit(mpi_result_type);
}


// El objetivo de master es dividir el trabajo entre los trabajadores y recibir los resultados
// de cada uno, para luego generar un reporte final con los resultados de todas las simulaciones
int master_process(SimulationSet* set, int size, int* equilibrium_states) {
    // Cantidad de workers es el total de procesos menos el maestro
    int num_workers = size - 1;
    // Indice de la siguiente simulacion a asignar
    int next_simulation = 0;
    // Contador de simulaciones completadas
    int completed_simulations = 0;
    // Total de simulaciones a realizar
    int total_simulations = set->num_simulations;
    
    printf("Proceso maestro iniciado con %d workers\n", num_workers);
    
    // Como lo que se va enviar y recibir son estructuras, es necesario
    // definir tipos MPI personalizados para las estructuras de configuracion y
    // resultados de simulacion, no vale solo los valores primitivos.
    // CONFIGUTACIoN DE SIMULACION
    MPI_Datatype mpi_config_type, mpi_result_type;
    create_mpi_types(&mpi_config_type, &mpi_result_type);
    
    // Bucle principal del maestro
    // (Mapeo dinamico) Mientras hayan simulaciones por asignar
    while (completed_simulations < total_simulations) {
        // Solicitar trabajo de los workers
        MPI_Status status;
        int message;
        
        // Recibir solicitud de trabajo de cualquier worker
        // Tag_work_request = 1
        MPI_Recv(&message, 1, MPI_INT, MPI_ANY_SOURCE, TAG_WORK_REQUEST, MPI_COMM_WORLD, &status);
        // Identificar que worker está solicitando trabajo
         // status.MPI_SOURCE contiene el rank del worker que envió la solicitud
        int worker_rank = status.MPI_SOURCE;
        
        // Si aun hay simulaciones por asignar, enviar la siguiente
        if (next_simulation < total_simulations) {
            // Hay más trabajo disponible
            SimulationConfig mpi_config = set->simulations[next_simulation];
            
            printf("Maestro: Asignando simulación %d al worker %d\n", next_simulation + 1, worker_rank);
            
            // Enviar configuración de simulación
            // Tag_work_assignment = 2
            MPI_Send(&mpi_config, 1, mpi_config_type, worker_rank, TAG_WORK_ASSIGNMENT, MPI_COMM_WORLD);
            
            // Aumentar ek contador de simulaciones asignadas
            next_simulation++;
        } else {
            // No hay más trabajo, se le avisa al worker
            // Tag_no_more_work = 3
            MPI_Send(&message, 1, MPI_INT, worker_rank, TAG_NO_MORE_WORK, MPI_COMM_WORLD);
        }
        
        // Verificar si hay resultados disponibles
        // Si se marca la flag como verdadera, significa que hay un resultado
        int flag;
        // Iprobe permite preguntar sin bloquear
        MPI_Iprobe(MPI_ANY_SOURCE, TAG_WORK_RESULT, MPI_COMM_WORLD, &flag, &status);
        
        // Si hay un resultado disponible, recibirlo
        if (flag) {
            MPISimulationResult result;
            // Tag_work_result = 4
            MPI_Recv(&result, 1, mpi_result_type, status.MPI_SOURCE, TAG_WORK_RESULT, MPI_COMM_WORLD, &status);
            
            printf("Maestro: Resultado recibido del worker %d para simulación %d\n", 
                   status.MPI_SOURCE, result.simulation_id + 1);
            
            // Almacenar resultado, lo hago en una lista para que sea facil de mostrar
            if (result.simulation_id >= 0 && result.simulation_id < total_simulations) {
                // Lo mas importente es la cantidad de estados antes del equilibrio
                equilibrium_states[result.simulation_id] = result.equilibrium_states;
            }
            // Aumentar el contador de simulaciones completadas :D
            completed_simulations++;
            printf("Progreso: %d/%d simulaciones completadas\n", completed_simulations, total_simulations);
        }
    }
    
    // Se supone que tiene que haber un segundo ciclo que asegure el anterior, pero por el momento lo ignorar
    // peor puede ser importante mas adelante
    
    // Si ya no quedan mas simulaciones, hay que avisar a los workers que paren
    int message = 0;
    for (int i = 1; i < size; i++) {
        // Tag_finish = 5
        MPI_Send(&message, 1, MPI_INT, i, TAG_FINISH, MPI_COMM_WORLD);
    }
    
    // Liberar los tipos personalidades de MPI
    MPI_Type_free(&mpi_config_type);
    MPI_Type_free(&mpi_result_type);
    
    return 0;
}

// El objetivo de los workers es recibir las simulaciones del maestro, ejecutarlas usando el codigo con OpenMP que hice antes
// Ojala y funcione
int worker_process(ProgramParams* params, int rank) {
    // Crear tipos de datos MPI (misma definición que en master)
    MPI_Datatype mpi_config_type, mpi_result_type;
    create_mpi_types(&mpi_config_type, &mpi_result_type);
    
    printf("Worker %d iniciado, hilos OpenMP disponibles: %d\n", rank, params->num_threads);
    
    // Configurar OpenMP
    // Cada worker usará el número de hilos especificado en los parametros
    omp_set_num_threads(params->num_threads);
    
    // Bucle principal del worker
    // Mientras el master no avise que se termino el trabajo
    while (true) {
        // Identificar cual worker es este
        int request = rank;
        
        // Solicitar trabajo al maestro
        // Tag_work_request = 1
        MPI_Send(&request, 1, MPI_INT, 0, TAG_WORK_REQUEST, MPI_COMM_WORLD);
        
        // Recibir respuesta del maestro
        MPI_Status status;
        // A difencia del Ibprobe, el probe bloquea hasta que hay un mensaje
        // Espera el mensaje pero sin recibirlo
        MPI_Probe(0, MPI_ANY_TAG, MPI_COMM_WORLD, &status);
        
        // Opciones
        // Si el master asigna una simulacion
        if (status.MPI_TAG == TAG_WORK_ASSIGNMENT) {
            // Recibir configuración de simulación
            SimulationConfig mpi_config;
            MPI_Recv(&mpi_config, 1, mpi_config_type, 0, TAG_WORK_ASSIGNMENT, MPI_COMM_WORLD, &status);
            
            printf("Worker %d: Ejecutando simulación %d (%s)\n", 
                   rank, mpi_config.simulation_id + 1, mpi_config.initial_plate_filename);
            
            // Ejecutar simulación
            // Cada worker accede al sistema de archivos compartido para leer su matriz
            // run_simulation de simulation.c
            SimulationResult result = run_simulation(&mpi_config, params->data_directory);
            
            // Preparar resultado para envío
            MPISimulationResult mpi_result;
            // Id de la simulación
            mpi_result.simulation_id = mpi_config.simulation_id;
            // Si se alcanzó el equilibrio
            mpi_result.success = result.equilibrium ? 1 : 0;
            // Cantidad de estados antes del equilibrio
            mpi_result.equilibrium_states = result.equilibrium ? (int)result.states_k : -1;
            
            // Si se alcanzó el equilibrio, guardar el estado final
            if (result.equilibrium && result.final_state) {
                // Guardar matriz resultante
                // save_result_matrix de simulation.c
                if (save_result_matrix(params->output_dir, mpi_config.initial_plate_filename,
                                     result.states_k, result.final_state)) {
                    printf("Worker %d: Simulación %d completada exitosamente (%d estados)\n", 
                           rank, mpi_config.simulation_id + 1, (int)result.states_k);
                } else {
                    printf("Worker %d: Error al guardar resultado de simulación %d\n", 
                           rank, mpi_config.simulation_id + 1);
                    mpi_result.success = 0;
                    mpi_result.equilibrium_states = -1;
                }
                free_matrix(result.final_state);
            } else {
                printf("Worker %d: Error en simulación %d: %s\n", 
                       rank, mpi_config.simulation_id + 1, result.error_message);
            }
            
            // Enviar resultado al maestro
            MPI_Send(&mpi_result, 1, mpi_result_type, 0, TAG_WORK_RESULT, MPI_COMM_WORLD);
            
        } else if (status.MPI_TAG == TAG_NO_MORE_WORK) {
            // No hay más trabajo, consumir el mensaje
            int dummy;
            MPI_Recv(&dummy, 1, MPI_INT, 0, TAG_NO_MORE_WORK, MPI_COMM_WORLD, &status);
            //printf("Worker %d: No hay más trabajo disponible\n", rank);
            
            // Si ya el master aviso que no hay mas trabajo, salir del bucle
        } else if (status.MPI_TAG == TAG_FINISH) {
            // Señal de terminación
            int dummy;
            MPI_Recv(&dummy, 1, MPI_INT, 0, TAG_FINISH, MPI_COMM_WORLD, &status);
            printf("Worker %d: Terminando\n", rank);
            break;
        }
    }
    
    // Liberar tipos MPI
    MPI_Type_free(&mpi_config_type);
    MPI_Type_free(&mpi_result_type);
    
    return 0;
}


// Esta funcion ya no se va a usar porque ahora se usa MPI para la comunicacion
/*int run_simulations(ProgramParams* params, SimulationSet* set,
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
}*/

int generate_simulation_report(ProgramParams* params, SimulationSet* set, int* equilibrium_states) {
    // Extraer el numero de trabajo del nombre del archivo (job001.txt -> 1)
    int job_number = 0;
    if (sscanf(params->job_filename, "job%d.txt", &job_number) != 1) {
        // Si no se puede extraer el numero, se toma 0
        job_number = 0;
    }
    // Generar el reporte tsv
    if (generate_report(job_number, set, set->num_simulations,
        equilibrium_states, params->output_dir) == 0) {
        printf("Reporte generado correctamente.\n");
        return 0;
    } else {
        printf("Error al generar el reporte.\n");
        return -1;
    }
}
