// Copyright <2025> <Stephannie Montanaro>

#ifndef MATRIX_H
#define MATRIX_H

/**
 * @file matrix.h
 * @brief Definición de estructuras y funciones para manejar matrices.
 * @details Este módulo permite crear, liberar e imprimir matrices que 
 * almacenan valores de temperatura utilizados en simulaciones térmicas.
 */


/**
 * @brief Estructura para almacenar una matriz de temperaturas.
 */
typedef struct {
    unsigned long rows;  /**< Cantidad de filas en la matriz. */
    unsigned long cols;  /**< Cantidad de columnas en la matriz. */
    double** data;       /**< Puntero a los datos de la matriz. */
} Matrix;

/**
 * @brief Crea una matriz con las dimensiones especificadas.
 * 
 * @param rows Número de filas de la matriz.
 * @param cols Número de columnas de la matriz.
 * @return Puntero a la matriz creada o NULL en caso de error.
 */
Matrix* create_matrix(unsigned long rows, unsigned long cols);

/**
 * @brief Libera la memoria de una matriz.
 * 
 * @param matrix Puntero a la matriz a liberar.
 */
void free_matrix(Matrix* matrix);

/**
 * @brief Imprime información sobre la matriz (dimensiones).
 * 
 * @param matrix Puntero a la matriz a inspeccionar.
 */
void print_matrix_info(const Matrix* matrix);

/**
 * @brief Imprime la matriz en formato de tabla.
 * 
 * @param matrix Puntero a la matriz a imprimir.
 */
void print_matrix(const Matrix* matrix);

#endif  // MATRIX_H
