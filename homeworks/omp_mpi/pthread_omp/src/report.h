// Copyright <2025> <Stephannie Montanaro>

#ifndef REPORT_H
#define REPORT_H

/**
 * @file report.h
 * @brief Declaraciones para la generación de informes de simulación.
 * @details Este archivo contiene funciones para:
 * - Formatear el tiempo desde un valor en segundos.
 * - Verificar o crear directorios para almacenar resultados.
 * - Generar archivos de reporte de simulaciones térmicas.
 */

#include <time.h>
#include "file_reader.h"

/**
 * @brief Convert given amount of @a seconds to an aproximate text
 * YYYY/MM/DD hh:mm:ss
 * 
 * @param seconds Amount of seconds elapsed from any point in time, no need
 * from 1970-Jan-01 00:00:00 GMT
 * @param text Pointer to a buffer of at least 48 chars
 * @param capacity Capacity of the pointed buffer array must be 48 or greater
 * @return The pointer to text
 */
char* format_time(const time_t seconds, char* text, const size_t capacity);

/**
 * @brief Verifica si un directorio existe y lo crea si no.
 * 
 * @param dir_path Ruta del directorio a verificar o crear.
 * @return 0 si el directorio ya existe o se creó correctamente, -1 en caso 
 * de error.
 */
int ensure_directory_exists(const char* dir_path);

/**
 * @brief Genera un informe basado en los datos de simulación.
 * 
 * @param job_number Número de trabajo asociado a la simulación.
 * @param set Conjunto de simulaciones a incluir en el informe.
 * @param sim_count Cantidad de simulaciones en el conjunto.
 * @param equilibrium_steps Arreglo con los pasos en que cada simulación alcanzó
 * el equilibrio.
 * @param outpu_dir Ruta de salida del archivo.
 * @return 0 si el informe se generó correctamente, -1 en caso de error.
 */
int generate_report(int job_number, const SimulationSet* set,
    int sim_count, const int* equilibrium_steps, const char* output_dir);

#endif  // REPORT_H
