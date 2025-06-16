// Copyright <2025> <Stephannie Montanaro>
// NOLINT(build/include_what_you_use)

/**
 * @file matrix.c
 * @brief Implementación de funciones para la manipulación de matrices.
 * @details Este archivo contiene la implementación de funciones para:
 * - Crear matrices dinámicamente.
 * - Liberar la memoria utilizada por matrices.
 * - Imprimir información general y contenido de matrices.
 * 
 * Las matrices se utilizan para representar los datos de temperatura
 * en simulaciones térmicas 2D.
 * @see matrix.h para las declaraciones de funciones y documentación.
 */

#include <stdio.h>
#include <stdlib.h>
#include "matrix.h"

Matrix* create_matrix(unsigned long rows, unsigned long cols) {
    /**
     * @note La matriz se reserva en dos niveles: primero los punteros
     * de fila y luego las columnas correspondientes.
     */
    // Reservar espacio para los datos de la matriz
    Matrix* matrix = (Matrix*)malloc(sizeof(Matrix));
    if (matrix == NULL) {
        return NULL;
    }
    // Guardar la cantidad de filas que dice el parametro
    matrix->rows = rows;
    // Guardar la cantidad de columnas que dice el parametro
    matrix->cols = cols;
    // Guardar memoria para las filas
    matrix->data = (double**)malloc(rows * sizeof(double*));
    if (matrix->data == NULL) {
        free(matrix);
        return NULL;
    }
    // Guardar memoria para cada columna
    for (unsigned long i = 0; i < rows; i++) {
        matrix->data[i] = (double*)malloc(cols * sizeof(double));
        if (matrix->data[i] == NULL) {
            /**
             * @warning Si falla la reserva de alguna fila, 
             * se libera todo lo que se haya reservado previamente.
             */
            // Liberar memoria ya asignada
            for (unsigned long j = 0; j < i; j++) {
                free(matrix->data[j]);
            }
            free(matrix->data);
            free(matrix);
            return NULL;
        }
    }
    return matrix;
}

void free_matrix(Matrix* matrix) {
    // Si la matriz esta vacia, no se hace nada
    if (matrix == NULL) {
        return;
    }
    // Si no esta vacio, se recorre y libera
    if (matrix->data != NULL) {
        for (unsigned long i = 0; i < matrix->rows; i++) {
            if (matrix->data[i] != NULL) {
                free(matrix->data[i]);
            }
        }
        free(matrix->data);
    }
    free(matrix);
}

void print_matrix_info(const Matrix* matrix) {
    if (matrix == NULL) {
        printf("Matriz vacía\n");
        return;
    }
    printf("Información de la matriz:\n");
    printf("Filas: %lu\n", matrix->rows);
    printf("Columnas: %lu\n", matrix->cols);
}

void print_matrix(const Matrix* matrix) {
    /**
     * @note Cada valor es mostrado con dos decimales, alineado por columna.
     */
    if (matrix == NULL || matrix->data == NULL) {
        printf("Matriz vacia o no inicializada\n");
        return;
    }
    printf("Contenido de la matriz (%lu x %lu):\n", matrix->rows, matrix->cols);
    for (unsigned long i = 0; i < matrix->rows; i++) {
        for (unsigned long j = 0; j < matrix->cols; j++) {
            printf("%8.2f ", matrix->data[i][j]);
        }
        printf("\n");
    }
}
