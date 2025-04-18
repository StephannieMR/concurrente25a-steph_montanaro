// Copyright <2025> <Stephannie Montanaro>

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
     matrixk1->data = (double**)malloc(rows * sizeof(double*));
     // Si no se pudo guardar memoria
     if (!matrixk1->data) {
         free(matrixk1);
         return NULL;
     }
 
     // Guardar memoria para las columnas de cada fila
     for (unsigned long i = 0; i < rows; i++) {
         matrixk1->data[i] = (double*)malloc(cols * sizeof(double));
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
         // Inicializar a cero (podria usar un calloc desde el inicio :/)
         for (unsigned long j = 0; j < cols; j++) {
             matrixk1->data[i][j] = 0.0;
         }
     }
     return matrixk1;
 }
 
 // Funcion para inicia una matriz extra para guardar k+1
 bool simulation_step(Matrix* current, Matrix* next, double time_step,
     double thermal_diffusivity, double cell_dimensions,
     double equilibrium_sensitivity) {
     bool equilibrium_reached = true;
     // Parte de la ecuacion que no depende de las celdas
     double dt_alpha_over_h2 = time_step * thermal_diffusivity / (cell_dimensions
         * cell_dimensions);
     // Actualizar temperaturas de las celdas internas
     // Se ignoran los bordes porque de ahi es donde se esta inyectando calor
     for (unsigned long i = 1; i < current->rows - 1; i++) {
         for (unsigned long j = 1; j < current->cols - 1; j++) {
             // Aplicar la formula de transferencia de calor
             double new_temp = current->data[i][j] + dt_alpha_over_h2 * (
                 current->data[i-1][j] +  // Celda de arriba
                 current->data[i][j+1] +  // Celda de la derecha
                 current->data[i+1][j] +  // Celda de abajo
                 current->data[i][j-1] -  // Celda de la izquierda
                 4 * current->data[i][j]);  // Celda actual por sus 4 vecinas
             // Verificar si se llego al equilibrio
             // Si la diferencia entre Ti,jk+1 y Ti,jk es mayor a e
             if (fabs(new_temp - current->data[i][j]) >
                 equilibrium_sensitivity) {
                 equilibrium_reached = false;
             }
             // Actualizar la temperatura en la matriz siguiente
             next->data[i][j] = new_temp;
         }
     }
     return equilibrium_reached;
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
 
 // Funcion principal de simulacion
 SimulationResult run_simulation(SimulationConfig* config,
     const char* data_directory) {
     SimulationResult result;
     result.equilibrium = false;
     result.states_k = 0;
     result.final_state = NULL;
     result.error_message[0] = '\0';
     // Leer la matriz inicial
     Matrix initial_plate;
     if (!read_matrix_file(data_directory, config->initial_plate_filename,
         &initial_plate)) {
         printf("Error al leer el archivo de matriz inicial: %s",
             config->initial_plate_filename);
         return result;
     }
     // Crear matrices para el estado actual y el siguiente
     Matrix* current_state = initialize_matrix(initial_plate.rows,
         initial_plate.cols);
     Matrix* next_state = initialize_matrix(initial_plate.rows,
         initial_plate.cols);
 
     /**
      * @warning Si falla la creación de las matrices, se libera toda la memoria
      * asignada previamente y se retorna el resultado con el mensaje de error.
      */
     // Si falla el crear las matrices
     if (!current_state || !next_state) {
         snprintf(result.error_message, sizeof(result.error_message),
                  "Error al asignar memoria para las matrices de la simulación");
         // Liberar memoria en caso de error
         if (current_state) free_matrix(current_state);
         if (next_state) free_matrix(next_state);
         // Liberar la matriz inicial
         for (unsigned long i = 0; i < initial_plate.rows; i++) {
             free(initial_plate.data[i]);
         }
         free(initial_plate.data);
         return result;
     }
     // Copiar la matriz inicial al estado actual
     for (unsigned long i = 0; i < initial_plate.rows; i++) {
         for (unsigned long j = 0; j < initial_plate.cols; j++) {
             current_state->data[i][j] = initial_plate.data[i][j];
             next_state->data[i][j] = initial_plate.data[i][j];
         }
     }
     // Liberar la matriz inicial ya que tenemos copias
     // Entre menos matrices tenga en memoria mejor
     for (unsigned long i = 0; i < initial_plate.rows; i++) {
         free(initial_plate.data[i]);
     }
     free(initial_plate.data);
     // Bucle principal de simulación
     // temp es una matriz temporal para no ensuciar la k+1
     // tal vez deberia considerar hacerlo directamente por memoria :/
     Matrix* temp;
     // While en lugar de un for para no limitar la cantidad de simulaciones
     result.states_k = 0;  // Inicializar en 0
     while (true) {  // Bucle infinito que solo se rompe al alcanzar equilibrio
         /**
          * @note Se realiza un paso de simulación, calculando el siguiente
          * estado y verificando si se alcanzó el equilibrio.
          */
         // Se pasa de k a k+1
         bool equilibrium = simulation_step(
             current_state, next_state,
             config->time_step_duration,
             config->thermal_diffusivity,
             config->cell_dimensions,
             config->equilibrium_sensitivity);
         /**
          * @note Se intercambian las matrices current_state y next_state en cada
          * iteración para mantener los datos actualizados sin necesidad de
          * realizar copias manuales.
          */
         // Intercambiar los punteros de las matrices
         temp = current_state;
         current_state = next_state;
         next_state = temp;
         // Incrementar el contador
         result.states_k++;
         /** @warning El bucle se romperá si se alcanza el equilibrio en la 
          * simulación. */
         // Si se ha alcanzado el equilibrio, terminar la simulación
         if (equilibrium) {
             result.equilibrium = true;
             break;
         }
     }
     // Guardar resultado final
     if (result.equilibrium) {
         // Guardar una copia de la matriz resultante
         result.final_state = initialize_matrix(current_state->rows,
             current_state->cols);
         if (result.final_state) {
             copy_matrix(result.final_state, current_state);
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