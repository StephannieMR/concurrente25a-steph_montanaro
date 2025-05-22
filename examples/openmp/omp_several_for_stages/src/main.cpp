// Copyright 2021 Jeisson Hidalgo <jeisson.hidalgo@ucr.ac.cr> CC-BY 4.0
#include <omp.h>
#include <iostream>

int main(int argc, char* argv[]) {
  // Recibir 3 argumentos desde la linea de comandos
  // Cantidad de hilos
  const int thread_count = argc >= 2 ? ::atoi(argv[1]) : omp_get_max_threads();
  // Cantidad de iteraciones por etapa
  const int iteration_count = argc >= 3 ? ::atoi(argv[2]) : thread_count;
  // Numero de etapas a ejecutar
  const int stage_count = argc >= 4 ? ::atoi(argv[3]) : thread_count;

  // Region paralela del codigo
  // Los hilos se crean una sola vez y viven hasta que el bloque termine
  // Se pasa el numero de hilos y las variables compartidas
  #pragma omp parallel num_threads(thread_count) \
    default(none) shared(std::cout, iteration_count, stage_count)
  {
    // Esto se ejecuta en cada hilo, pero todos los hilos entran en este bucle
    // Cada iteración representa una etapa
    for(int stage = 0; stage < stage_count; ++stage) {
      // Se reparte el trabajo por etapa
      #pragma omp for  // Reparte el bucle entre los hilos activos
      for (int iteration = 0; iteration < iteration_count; ++iteration) {
        #pragma omp critical(stdout)  // Asegura que solo un hilo imprima
        std::cout << "stage " << stage + 1 << ": " << omp_get_thread_num()
        << '/' << omp_get_num_threads() << ": iteration " << iteration << '/'
        << iteration_count << std::endl;
      }
      // Salto de línea después de cada etapa, solo un hilo a la vez
      #pragma omp single
      std::cout << /*omp_get_thread_num() <<*/ std::endl;
      // #pragma omp barrier
    }
  }
  return 0;
}
