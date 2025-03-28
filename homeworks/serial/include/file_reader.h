#ifndef FILE_READER_H
#define FILE_READER_H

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

// Función para leer el archivo de configuración con múltiples simulaciones
int read_job_file( const char* directory, const char* filename,
    SimulationSet* set);

// Función para liberar memoria de la estructura de simulaciones
void free_simulation_set(SimulationSet* set);

#endif // FILE_READER_H