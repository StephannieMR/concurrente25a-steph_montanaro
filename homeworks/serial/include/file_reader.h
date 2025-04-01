#ifndef FILE_READER_H
#define FILE_READER_H

#include "../include/matrix.h"

/**
 * @brief Estructura para almacenar la configuración de una simulación.
 */
typedef struct {
    char initial_plate_filename[256];  /**< Nombre del archivo de la lámina inicial. */
    double time_step_duration;         /**< Duración de cada etapa (t) en segundos. */
    double thermal_diffusivity;        /**< Difusividad térmica (a). */
    double cell_dimensions;            /**< Dimensiones h de las celdas. */
    double equilibrium_sensitivity;    /**< Sensibilidad del punto de equilibrio (e). */
} SimulationConfig;

/**
 * @brief Estructura para almacenar múltiples simulaciones.
 */
typedef struct {
    SimulationConfig* simulations;
    int num_simulations;
} SimulationSet;

/**
 * @brief Lee el archivo de configuración de simulaciones.
 * 
 * @param directory Directorio donde se encuentra el archivo.
 * @param filename Nombre del archivo de configuración.
 * @param set Puntero a la estructura donde se almacenarán las simulaciones.
 * @return 0 si la lectura fue exitosa, -1 en caso de error.
 */
int read_job_file( const char* directory, const char* filename,
    SimulationSet* set);

/**
 * @brief Lee una matriz desde un archivo binario.
 * 
 * @param directory Directorio donde se encuentra el archivo.
 * @param filename Nombre del archivo binario de la matriz.
 * @param matrix Puntero a la estructura de la matriz donde se almacenarán los
 * datos.
 * @return 0 si la lectura fue exitosa, -1 en caso de error.
 */
int read_matrix_file(const char* directory, const char* filename,
    Matrix* matrix);

/**
 * @brief Libera la memoria de la estructura de simulaciones.
 * 
 * @param set Puntero a la estructura de simulaciones a liberar.
 */
void free_simulation_set(SimulationSet* set);

#endif // FILE_READER_H