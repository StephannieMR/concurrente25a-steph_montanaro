#ifndef MATRIX_H
#define MATRIX_H

// Estructura para almacenar una matriz de temperaturas
typedef struct {
    unsigned long rows;      // Cantidad de filas
    unsigned long cols;      // Cantidad de columnas
    double** data;           // Datos de la lamina
} Matrix;

// Funciones para manipular matrices
Matrix* create_matrix(unsigned long rows, unsigned long cols);
void free_matrix(Matrix* matrix);
void print_matrix_info(const Matrix* matrix);
void print_matrix(const Matrix* matrix);

#endif // MATRIX_H