// Copyright <2025> <Stephannie Montanaro>
#include "../include/report.h"
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <sys/stat.h>
#include <errno.h>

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
        // El directorio no existe, intentar crearlo
        #ifdef _WIN32
            // En Windows
            int result = mkdir(dir_path);
        #else
            // En sistemas UNIX/Linux o Mac
            int result = mkdir(dir_path, 0755);
        #endif
        if (result != 0) {
            fprintf(stderr, "Error al crear el directorio %s: %s\n",
                    dir_path, strerror(errno));
            return -1;
        }
        printf("Directorio creado: %s\n", dir_path);
    }
    return 0;
}

int generate_report(int job_number, const SimulationSet* set,
    int sim_count, const int* equilibrium_states) {
    char filename[20];
    snprintf(filename, sizeof(filename), "job%03d.tsv", job_number);

    FILE* report_file = fopen(filename, "w");
    if (!report_file) {
        fprintf(stderr, "Error: No se pudo crear el archivo de reporte %s\n",
            filename);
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

        // Escribir la línea del reporte
        /** Formato:
         *  - Nombre del archivo que contiene la lamina en el estado resultante
         *  - Duracion de cada etapa en segundos
         *  - Difusividad termica
         *  - Alto y ancho de las celdas
         *  - Sensibilidad del punto de equilibrio
         *  - Cantidad de estados k que transcurrieron hasta llegar al equilibrio
         *  - Tiempo transcurrido hasta llegar al equilibrio
         */
        fprintf(report_file, "%s\t%.0f\t%.2f\t%.0f\t%.2f\t%d\t%s\n",
            config->initial_plate_filename,
            config->time_step_duration,
            config->thermal_diffusivity,
            config->cell_dimensions,
            config->equilibrium_sensitivity,
            equilibrium_states[i],
            time_str);
    }

    fclose(report_file);
    return 0;
}
