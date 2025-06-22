// Copyright 2024 ECCI-UCR CC-BY-4
#include <omp.h>
#include <cstdlib>

#include <algorithm>
#include <iostream>

#include "Mpi.hpp"

// Funciones auxiliares para calcular el inicio y el fin de los rangos
int calculate_start(int rank, int end, int workers, int begin);
int calculate_finish(int rank, int end, int workers, int begin);

int main(int argc, char* argv[]) {
  try {
    // Inicializa MPI
    Mpi mpi(argc, argv);
    // Argumentos de la línea de comandos
    if (argc == 3) {
      const int overall_start = atoi(argv[1]);
      const int overall_finish = atoi(argv[2]);

      // Calcula el rango de trabajo para cada proceso
      const int process_start = calculate_start(mpi.rank(), overall_finish
        , mpi.size(), overall_start);
      const int process_finish = calculate_finish(mpi.rank(), overall_finish
        , mpi.size(), overall_start);
      const int process_size = process_finish - process_start;

      std::cout << mpi.getHostname() << ':' << mpi.getProcessNumber()
          << ": range [" << process_start << ", " << process_finish
          << "[ size " << process_size << std::endl;

    // Paralelismo con OpenMP
      #pragma omp parallel default(none) \
        shared(process_start, process_finish, std::cout, mpi)
        {  // NOLINT(whitespace/braces)
        // Variables privadas para cada hilo
        int thread_start = -1;
        int thread_finish = -1;
        // Cada hilo calcula su rango de trabajo
        #pragma omp for
        for (int index = process_start; index < process_finish; ++index) {
          // do_task();
          if (thread_start == -1) {
            thread_start = index;
          }
          thread_finish = index + 1;
        }
        const int thread_size = thread_finish - thread_start;

        // Imprime el rango de trabajo de cada hilo
        #pragma omp critical(print)
        std::cout << '\t' << mpi.getHostname() << ':' << mpi.getProcessNumber()
        << '.' << omp_get_thread_num() << ": range [" << thread_start << ", "
            << thread_finish << "[ size " << thread_size << std::endl;
      }

    } else {
      // Si no se pasan los argumentos correctos, muestra un mensaje de uso
      std::cerr << "usage: hybrid_distr_arg start finish" << std::endl;
    }
  } catch (const std::exception& error) {
    std::cerr << "error: " << error.what() << std::endl;
  }
  return 0;
}

// Devuelve el inicio del rango de trabajo para un proceso dado
int calculate_start(int rank, int end, int workers, int begin) {
  const int range = end - begin;
  return begin + rank * (range / workers) + std::min(rank, range % workers);
}

// El fin de un proceso es el inicio del siguiente proceso
int calculate_finish(int rank, int end, int workers, int begin) {
  return calculate_start(rank + 1, end, workers, begin);
}
