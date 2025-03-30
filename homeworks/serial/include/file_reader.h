#ifndef FILE_READER_H
#define FILE_READER_H

#include "../include/matrix.h"

// Estructura para almacenar la configuración de una simulación
typedef struct {
    char initial_plate_filename[256];  // Nombre del archivo de lamina inicial
    double time_step_duration;         // Duración de cada etapa (t) en segundos
    double thermal_diffusivity;        // Difusividad térmica (a)
    double cell_dimensions;            // Dimensiones h de las celdas
    double equilibrium_sensitivity;    // Sensibilidad del punto de equilibrio (e)
} SimulationConfig;

// Estructura para almacenar múltiples simulaciones
typedef struct {
    SimulationConfig* simulations;
    int num_simulations;
} SimulationSet;

// Funcion para leer el archivo de trabajo
int read_job_file( const char* directory, const char* filename,
    SimulationSet* set);

// Funcion para leer una matriz desde el .bin
int read_matrix_file(const char* directory, const char* filename,
    Matrix* matrix);

// Funcion para liberar memoria de la estructura de simulaciones
void free_simulation_set(SimulationSet* set);

#endif // FILE_READER_H