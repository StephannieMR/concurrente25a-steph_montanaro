// Copyright <2025> <Stephannie Montanaro>

#ifndef FILE_READER_H
#define FILE_READER_H

/**
 * @file file_reader.h
 * @brief Definiciones y prototipos para la lectura de archivos de simulación y
 * matrices.
 *
 * @details Este archivo contiene las estructuras y funciones necesarias para:
 * - Leer configuraciones de simulación desde archivos de texto.
 * - Leer matrices desde archivos binarios.
 * - Liberar memoria asociada a los datos leídos.
 */

#include "matrix.h"

/**
 * @brief Estructura para almacenar la configuración de una simulación.
 */
typedef struct {
    /**< Nombre del archivo de la lámina inicial. */
    char initial_plate_filename[256];
    /**< Duración de cada etapa (t) en segundos. */
    double time_step_duration;
    /**< Difusividad térmica (a). */
    double thermal_diffusivity;
    /**< Dimensiones h de las celdas. */
    double cell_dimensions;
    /**< Sensibilidad del punto de equilibrio (e). */
    double equilibrium_sensitivity;
    /**< Cantidad de hilos a usar en la simulación. */
    unsigned int num_threads;
    /**< Id de la simulacion */
    int simulation_id;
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
 * @return Cantidad de simulaciones leídas si tiene éxito, 0 en caso de error.
 */
int read_job_file(const char* directory, const char* filename,
    SimulationSet* set);

/**
 * @brief Lee una matriz desde un archivo binario.
 * 
 * @param directory Directorio donde se encuentra el archivo.
 * @param filename Nombre del archivo binario de la matriz.
 * @param matrix Puntero a la estructura de la matriz donde se almacenarán los
 * datos.
 * @return 1 si la lectura fue exitosa, 0 en caso de error.
 */
int read_matrix_file(const char* directory, const char* filename,
    Matrix* matrix);

/**
 * @brief Libera la memoria de la estructura de simulaciones.
 * 
 * @param set Puntero a la estructura de simulaciones a liberar.
 */
void free_simulation_set(SimulationSet* set);

#endif  // FILE_READER_H
