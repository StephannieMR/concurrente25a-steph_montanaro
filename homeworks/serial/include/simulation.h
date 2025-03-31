// Copyright <2025> <Stephannie Montanaro>

#ifndef SIMULATION_H
#define SIMULATION_H

#include <stdbool.h>
#include "../include/file_reader.h"

// Estructura para almacenar los resultados de la simulación
typedef struct {
    bool equilibrium;      // Indica si se alcanzó el equilibrio
    unsigned int states_k;       // Número de iteraciones realizadas
    Matrix* final_state;           // Estado final de la lámina
    char error_message[256];       // Mensaje de error (si lo hay)
} SimulationResult;

// Funcion para inicia una matriz extra para guardar k+1
Matrix* initialize_matrix(unsigned long rows, unsigned long cols);

// Simula los calculos para pasar de k a k+1
bool simulation_step(Matrix* current, Matrix* next, double time_step, 
                           double thermal_diffusivity, double cell_dimensions, 
                           double equilibrium_sensitivity);

// Funcion para guardar la matriz resultante en un archivo tsv
bool save_result_matrix(const char* directory, unsigned long plate_number,
    unsigned long equilibrium_state, Matrix* mat);

// Funcion para copiar una matriz a otra
void copy_matrix(Matrix* dest, Matrix* src);

// Funcion principal de simulacion
// Simula la transferencia de calor hasta que se llegue al equilobrio
SimulationResult run_simulation(SimulationConfig* config, const char* data_directory);

#endif // SIMULATION_H