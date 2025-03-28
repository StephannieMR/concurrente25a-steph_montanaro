// Copyright <2025> <Stephannie Montanaro>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/file_reader.h"

int read_job_file(const char* directory, const char* filename,
    SimulationSet* set) {
    // Inicializar la estructura
    set->simulations = NULL;
    set->num_simulations = 0;

    // Construir la ruta completa del archivo
    char full_path[512];
    snprintf(full_path, sizeof(full_path), "%s/%s", directory, filename);

    // Abrir el archivo
    FILE *file = fopen(full_path, "r");
    if (file == NULL) {
        fprintf(stderr, "Error: No se puede abrir el archivo %s\n", full_path);
        return 0;
    }

    // Buffer para leer cada línea
    char line[512];

    // Leer lineas del archivo
    while (fgets(line, sizeof(line), file)) {
        // realloc() cambia el tamaño de un bloque de almacenamiento reservado
        // anteriormente
        SimulationConfig* temp = realloc(set->simulations,
            (set->num_simulations + 1) * sizeof(SimulationConfig));

        // Verificar si la realocacion fue exitosa
        if (temp == NULL) {
            fprintf(stderr, "Error: No se pudo asignar memoria\n");
            free(set->simulations);
            fclose(file);
            return 0;
        }

        set->simulations = temp;
        SimulationConfig* config = &set->simulations[set->num_simulations];

        // Formato de la simulaciones en el archivo de trabajo
        if (sscanf(line, "%255s %lf %lf %lf %lf",
            config->initial_plate_filename, &config->time_step_duration,
            &config->thermal_diffusivity, &config->cell_dimensions,
            &config->equilibrium_sensitivity) == 5) {
            // Incrementar el contador de simulaciones si se lee correctamente
            set->num_simulations++;
        }
    }

    fclose(file);
    return set->num_simulations;
}

// Función para liberar la memoria asignada
void free_simulation_set(SimulationSet* set) {
    if (set->simulations != NULL) {
        free(set->simulations);
        set->simulations = NULL;
        set->num_simulations = 0;
    }
}
