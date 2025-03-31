#ifndef REPORT_H
#define REPORT_H

#include <time.h>
#include "../include/file_reader.h" 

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

// Funcion para verificar si un directorio existe y crearlo si no
int ensure_directory_exists(const char* dir_path);

int generate_report(int job_number, const SimulationSet* set,
    int sim_count, const int* equilibrium_steps);

#endif /* REPORT_H */