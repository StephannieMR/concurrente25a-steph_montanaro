// Copyright <2025> <Stephannie Montanaro>
// NOLINT(build/include_what_you_use)

/**
 * @file report.c
 * @brief Implementación de funciones para la generación de informes.
 * @details Contiene funciones auxiliares para:
 * - Formatear tiempos desde segundos.
 * - Verificar y crear directorios si no existen.
 * - Generar reportes en formato TSV con resultados de simulaciones térmicas.
 * 
 * @see report.h para las declaraciones de funciones y documentación.
 */

#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <sys/stat.h>
#include <errno.h>
#include "report.h"

char* format_time(const time_t seconds, char* text, const size_t capacity) {
    assert(text);
    assert(capacity >= 48);
    // Disable cpplint warning, gmtime is thread-safe
    const struct tm gmt = *gmtime(&seconds);  // NOLINT(runtime/threadsafe_fn)
    // We use sprintf instead of strftime because seconds are a relative elapsed
    // time from an arbitrary point in time, not from 1970-Jan-01 00:00:00 GMT
    snprintf(text, capacity, "%04d/%02d/%02d\t%02d:%02d:%02d", gmt.tm_year - 70,
        gmt.tm_mon, gmt.tm_mday - 1, gmt.tm_hour, gmt.tm_min, gmt.tm_sec);
    return text;
}

int ensure_directory_exists(const char* dir_path) {
    struct stat st = {0};
    // Verificar si el directorio ya existe
    if (stat(dir_path, &st) == -1) {
        /**
         * @note Si el directorio no existe, se intenta crear. 
         * Se usan permisos 0755 en sistemas Unix.
         */
        #ifdef _WIN32
            // En Windows
            int result = mkdir(dir_path);
        #else
            // En sistemas UNIX/Linux o Mac
            int result = mkdir(dir_path, 0755);
        #endif
        if (result != 0) {
            /**
             * @warning Si falla la creación del directorio, se informa el error
             * usando strerror para mostrar la causa.
             */
            fprintf(stderr, "Error al crear el directorio %s: %s\n",
                    dir_path, strerror(errno));
            return -1;
        }
        printf("Directorio creado: %s\n", dir_path);
    }
    return 0;
}

int generate_report(int job_number, const SimulationSet* set,
    int sim_count, const int* equilibrium_states, const char* output_dir) {
    char filepath[256];
    char filename[20];
    // Generar el nombre del archivo
    snprintf(filename, sizeof(filename), "job%03d.tsv", job_number);

    // Construir la ruta completa concatenando el directorio y el nombre del
    // archivo
    snprintf(filepath, sizeof(filepath), "%s/%s", output_dir, filename);

    FILE* report_file = fopen(filepath, "w");
    if (!report_file) {
        fprintf(stderr, "Error: No se pudo crear el archivo de reporte %s\n",
            filepath);
        return -1;
    }

    for (int i = 0; i < sim_count; i++) {
        const SimulationConfig* config = &set->simulations[i];

        // Si hubo un error en la simulación, saltar esta línea
        if (equilibrium_states[i] < 0) {
            continue;
        }

        // Calcular el tiempo en segundos
        time_t seconds = equilibrium_states[i] * config->time_step_duration;

        // Formatear el tiempo
        char time_str[50];
        format_time(seconds, time_str, sizeof(time_str));

        /**
         * @note El archivo contiene una línea por simulación con los siguientes
         * campos:
         * - Nombre del archivo de lámina
         * - Duración del paso temporal
         * - Difusividad térmica
         * - Dimensiones de celda
         * - Sensibilidad al equilibrio
         * - Cantidad de pasos hasta el equilibrio
         * - Tiempo formateado
         */
        fprintf(report_file, "%-12s\t%-4.0f\t%-4g\t%-4.0f\t%-7g\t%-7d\t%s\n",
            config->initial_plate_filename,
            config->time_step_duration,
            config->thermal_diffusivity,
            config->cell_dimensions,
            config->equilibrium_sensitivity,
            equilibrium_states[i],
            time_str);
    }

    fclose(report_file);
    printf("Reporte generado en: %s\n", filepath);
    return 0;
}
