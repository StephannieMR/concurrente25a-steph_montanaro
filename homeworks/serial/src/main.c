// Copyright <2025> <Stephannie Montanaro>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/file_reader.h"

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

    // Estructura para almacenar las simulaciones
    SimulationSet set;

    // Leer el archivo de configuracion
    int num_simulations = read_job_file(data_directory, job_filename, &set);
    if (num_simulations == 0) {
        fprintf(stderr, "Error al leer el archivo de configuración\n");
        return EXIT_FAILURE;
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

        Matrix plate;
        if (read_matrix_file(data_directory,
            set.simulations[i].initial_plate_filename, &plate)) {
            print_matrix_info(&plate);
            print_matrix(&plate);
            printf("\n");
            // Liberar la memoria de la matriz
            for (unsigned long j = 0; j < plate.rows; j++) {
                free(plate.data[j]);
            }
            free(plate.data);  // También necesitas liberar plate.data
        }  // Final if
  }  // Final for

    // Liberar memoria
    free_simulation_set(&set);

    return EXIT_SUCCESS;
}
