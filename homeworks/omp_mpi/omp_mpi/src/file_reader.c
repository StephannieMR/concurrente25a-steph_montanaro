// Copyright <2025> <Stephannie Montanaro>
// NOLINT(build/include_what_you_use)

/**
 * @file file_reader.c
 * @brief Implementación de funciones para la lectura de archivos de simulación
 * y matrices.
 * @details Este archivo contiene la implementación de funciones para:
 * - Leer archivos de texto con configuraciones de simulaciones térmicas.
 * - Leer archivos binarios que contienen matrices de datos (temperaturas).
 * - Liberar memoria asociada a las simulaciones cargadas.
 * 
 * @see file_reader.h para las declaraciones de funciones y documentación.
 * Se hace uso de manejo básico de archivos y memoria dinámica en C.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "file_reader.h"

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
        /** @note Se realoca memoria por cada línea leída del archivo. */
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

        /**
         * @warning Si la línea no contiene los cinco elementos esperados,
         * se ignora y no se incrementa el contador.
         */
        // Formato de la simulaciones en el archivo de trabajo
        if (sscanf(line, "%255s %lf %lf %lf %lf",
            config->initial_plate_filename, &config->time_step_duration,
            &config->thermal_diffusivity, &config->cell_dimensions,
            &config->equilibrium_sensitivity) == 5) {
            // Darle un numero unico a cada simualcion para que sirva de ID
            config->simulation_id = set->num_simulations;
            // Incrementar el contador de simulaciones si se lee correctamente
            set->num_simulations++;
        }
    }

    fclose(file);
    return set->num_simulations;
}

int read_matrix_file(const char* directory, const char* filename,
    Matrix* matrix) {
    char filepath[512];
    // Construir la ruta completa al archivo
    snprintf(filepath, sizeof(filepath), "%s/%s", directory, filename);
    // Abrir el archivo binario para lectura
    FILE* file = fopen(filepath, "rb");
    if (file == NULL) {
        printf("Error: No se pudo abrir el archivo %s\n", filepath);
        return 0;
    }
    // Leer la cantidad de filas (8 bytes)
    if (fread(&matrix->rows, sizeof(unsigned long), 1, file) != 1) {
        printf("Error: No se pudo leer el número de filas\n");
        fclose(file);
        return 0;
    }
    // Leer la cantidad de columnas (8 bytes)
    if (fread(&matrix->cols, sizeof(unsigned long), 1, file) != 1) {
        printf("Error: No se pudo leer el número de columnas\n");
        fclose(file);
        return 0;
    }

    /** @note Se reserva memoria fila por fila. */
    // Crear la matriz con las dimensiones leidas
    // Guardar memoria para cada fila
    matrix->data = (double**)malloc(matrix->rows * sizeof(double*));
    if (matrix->data == NULL) {
        printf("Error: No se pudo asignar memoria para las filas\n");
        fclose(file);
        return 0;
    }
    // Guardar memoria para cada columna
    for (unsigned long i = 0; i < matrix->rows; i++) {
        matrix->data[i] = (double*)malloc(matrix->cols * sizeof(double));
        // Si no se logro reservar memoria para una columna
        if (matrix->data[i] == NULL) {
            printf("Error: No se pudo asignar memoria para la fila %lu\n", i);
            // Liberar memoria ya asignada
            for (unsigned long j = 0; j < i; j++) {
                free(matrix->data[j]);
            }
            free(matrix->data);
            // Como no se pudo se marca que la martriz esta vacia
            matrix->data = NULL;
            fclose(file);
            return 0;
        }
    }
     // Leer los datos de temperatura
     for (unsigned long i = 0; i < matrix->rows; i++) {
        // Si no se pudo leer algun dato
         if (fread(matrix->data[i], sizeof(double), matrix->cols, file)
         != matrix->cols) {
            printf(
                "Error: No se pudieron leer las temperatura para la fila %lu\n"
                , i);
             // Liberar memoria ya asignada
             for (unsigned long j = 0; j < matrix->rows; j++) {
                 free(matrix->data[j]);
             }
             free(matrix->data);
             // Como no se pudo se marca que la martriz esta vacia
             matrix->data = NULL;
             fclose(file);
             return 0;
         }
     }
    // Cerrar el archivo
    fclose(file);
    printf("Matriz leida correctamente. Dimensiones: %lu x %lu\n\n",
        matrix->rows, matrix->cols);
    return 1;
}

void free_simulation_set(SimulationSet* set) {
    if (set->simulations != NULL) {
        /**
         * @note Se libera la memoria reservada dinámicamente para simulaciones.
         */
        free(set->simulations);
        set->simulations = NULL;
        set->num_simulations = 0;
    }
}
