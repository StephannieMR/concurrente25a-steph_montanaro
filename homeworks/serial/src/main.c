// Copyright <2025> <Stephannie Montanaro>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/file_reader.h"
#include "../include/simulation.h"
#include "../include/report.h"

// make run ARGS="job001.txt jobs"
int main(int argc, char *argv[]) {
    // Verificar que se pasen exactamente 2 argumentos
    if (argc != 3) {
        fprintf(stderr, "Uso: <archivo_trabajo> <directorio_datos>\n");
        return EXIT_FAILURE;
    }

    // Obtener nombre del archivo de trabajo y directorio de datos
    char *job_filename = argv[1];
    char *data_directory = argv[2];
    const char* output_dir = "./output";

    // Asegurar que el directorio de salida existe
    if (ensure_directory_exists(output_dir) != 0) {
        fprintf(stderr, "Error: No se pudo crear el directorio de salida %s\n",
            output_dir);
        return EXIT_FAILURE;
    }

    // Estructura para almacenar las simulaciones
    SimulationSet set;

    // Leer el archivo de trabajo
    int num_simulations = read_job_file(data_directory, job_filename, &set);
    if (num_simulations == 0) {
        fprintf(stderr, "Error al leer el archivo de trabajo\n");
        return EXIT_FAILURE;
    }

    // Arreglo para almacenar los pasos hasta el equilibrio de cada simulación
    int* equilibrium_states = (int*)malloc(num_simulations * sizeof(int));
    if (!equilibrium_states) {
        fprintf(stderr,
            "Error: No se pudo asignar memoria para equilibrium_steps\n");
        free_simulation_set(&set);
        return EXIT_FAILURE;
     }
     // Inicializar con valores negativos por si falla
     for (int i = 0; i < num_simulations; i++) {
        equilibrium_states[i] = -1;
     }

    // Imprimir los valores leidos para cada simulacion
    printf("Numero total de simulaciones: %d\n\n", num_simulations);
    for (int i = 0; i < num_simulations; i++) {
        SimulationConfig* config = &set.simulations[i];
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

        // Por el momento se va a imprimir el estado inicial de la matriz
        Matrix plate;
        if (read_matrix_file(data_directory,
            set.simulations[i].initial_plate_filename, &plate)) {
            // print_matrix_info(&plate);
            // print_matrix(&plate);
            printf("\n");
            // Liberar la memoria de la matriz
            for (unsigned long j = 0; j < plate.rows; j++) {
                free(plate.data[j]);
            }
            free(plate.data);  // También necesitas liberar plate.data
        }  // Final if

        // Ejecutar la simulacion
        printf("Ejecutando simulación %d...\n", i + 1);
        SimulationResult result = run_simulation(config, data_directory);
        // Mostrar resultados
        if (result.equilibrium) {
            printf("Simulación %d completada con éxito:\n", i + 1);
            printf("  Estados antes de llegar al equilibrio: %u\n",
                result.states_k);
            printf("  Estado final de la lámina:\n");
            if (result.final_state) {
                // print_matrix(result.final_state);
                // Guardar el estado final en un archivo binario
                if (save_result_matrix(output_dir,
                    config->initial_plate_filename, result.states_k,
                    result.final_state)) {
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
    }  // Final for

    // Extraer el numero de trabajo del nombre del archivo (job001.txt -> 1)
    int job_number = 0;
    if (sscanf(job_filename, "job%d.txt", &job_number) != 1) {
        // Si no se puede extraer el numero, se toma 0
        job_number = 0;
    }
    // Generar el reporte tsv
    if (generate_report(job_number, &set, num_simulations, equilibrium_states)
        == 0) {
        printf("Reporte generado correctamente.\n");
    } else {
        printf("Error al generar el reporte.\n");
    }

    // Liberar memoria
    free_simulation_set(&set);
    free(equilibrium_states);

    return EXIT_SUCCESS;
}
