// Copyright <2025> <Stephannie Montanaro>

#ifndef SIMULATION_H
#define SIMULATION_H

/**
 * @file simulation.h
 * @brief Módulo principal de simulación térmica.
 * @details Este módulo contiene las funciones necesarias para ejecutar
 * la simulación de transferencia de calor en una lámina, calculando su 
 * evolución temporal hasta alcanzar el equilibrio térmico.
 */

#include <stdbool.h>
#include "file_reader.h"

/**
 * @brief Estructura para almacenar los resultados de la simulación.
 */
typedef struct {
    bool equilibrium;         /**< Indica si se alcanzó el equilibrio. */
    unsigned int states_k;    /**< Número de iteraciones realizadas. */
    Matrix* final_state;      /**< Estado final de la lámina. */
    char error_message[256];  /**< Mensaje de error (si lo hay). */
} SimulationResult;


/**
 * @brief Inicializa una matriz para almacenar el estado k+1.
 * 
 * @param rows Número de filas de la matriz.
 * @param cols Número de columnas de la matriz.
 * @return Puntero a la matriz creada o NULL en caso de error.
 */
Matrix* initialize_matrix(unsigned long rows, unsigned long cols);

/**
 * @brief Realiza un paso de simulación para calcular el estado siguiente (k+1).
 * 
 * @param current Matriz del estado actual (k).
 * @param next Matriz donde se almacenará el estado siguiente (k+1).
 * @param time_step Duración de cada paso de tiempo.
 * @param thermal_diffusivity Difusividad térmica.
 * @param cell_dimensions Dimensiones de cada celda.
 * @param equilibrium_sensitivity Sensibilidad del equilibrio térmico.
 * @return true si se alcanzó el equilibrio, false en caso contrario.
 */
bool simulation_step(Matrix* current, Matrix* next, double time_step,
    double thermal_diffusivity, double cell_dimensions,
    double equilibrium_sensitivity);

/**
 * @brief Guarda la matriz resultante de la simulación en un archivo TSV.
 * 
 * @param directory Directorio donde se guardará el archivo.
 * @param initial_plate_filename Nombre del archivo base de la lámina inicial.
 * @param equilibrium_state Número estados necesarios para el equilibrio.
 * @param plate Puntero a la matriz final de la simulación.
 * @return true si el archivo se guardó correctamente, false en caso de error.
 */
bool save_result_matrix(const char* directory,
    const char* initial_plate_filename, unsigned long equilibrium_state,
    Matrix* plate);

/**
 * @brief Copia el contenido de una matriz en otra.
 * 
 * @param dest Matriz de destino.
 * @param src Matriz de origen.
 */
void copy_matrix(Matrix* dest, Matrix* src);

/**
 * @brief Ejecuta la simulación de transferencia de calor hasta alcanzar el
 * equilibrio.
 * 
 * @param config Configuración de la simulación.
 * @param data_directory Directorio donde se encuentran los datos de entrada.
 * @return Estructura con los resultados de la simulación.
 */
SimulationResult run_simulation(SimulationConfig* config,
    const char* data_directory);

#endif  // SIMULATION_H
