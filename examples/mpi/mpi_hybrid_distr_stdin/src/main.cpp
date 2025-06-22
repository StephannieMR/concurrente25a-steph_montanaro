// Copyright 2024 ECCI-UCR CC-BY-4
#include <omp.h>
#include <cstdlib>

#include <algorithm>
#include <iostream>
#include <vector>

#include "Mpi.hpp"

// Funciones auxiliares para calcular el inicio y el fin de los rangos
int calculate_start(int rank, int end, int workers, int begin);
int calculate_finish(int rank, int end, int workers, int begin);

int main(int argc, char* argv[]) {
  try {
    // Inicializa MPI
    Mpi mpi(argc, argv);
    int overall_start = -1;
    int overall_finish = -1;
    if (argc == 3) {
      // Si se pasan los argumentos correctos, los convierte a enteros
      // y los asigna a overall_start y overall_finish
      overall_start = atoi(argv[1]);
      overall_finish = atoi(argv[2]);
    } else {
      // Si no se pasan los argumentos correctos, solicita al proceso 0
      // que ingrese los valores de inicio y fin a través de la entrada estándar
      if (mpi.rank() == 0) {
        std::cin >> overall_start >> overall_finish;
        for (int destination = 1; destination < mpi.size(); ++destination) {
          // if (MPI_Send(&overall_start, /*count*/ 1, MPI_INT, destination,
          //   /*tag*/ 0, MPI_COMM_WORLD) != MPI_SUCCESS) {
          //   throw Mpi::Error("could not send start", mpi);
          // }
          // if (MPI_Send(&overall_finish, /*count*/ 1, MPI_INT, destination,
          //   /*tag*/ 0, MPI_COMM_WORLD) != MPI_SUCCESS) {
          //   throw Mpi::Error("could not send finish", mpi);
          // }
          // mpi.send(overall_start, destination, 0);
          // mpi.send(overall_finish, destination, 0);
          std::vector<int> range = {overall_start, overall_finish};
          mpi.sendVector(range, destination);
        }
      } else {
        // if (MPI_Recv(&overall_start, /*count*/ 1, MPI_INT, /*source*/ 0,
        //   /*tag*/ 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE) != MPI_SUCCESS) {
        //   throw Mpi::Error("could not receive start", mpi);
        // }
        // if (MPI_Recv(&overall_finish, /*count*/ 1, MPI_INT, /*source*/ 0,
        //   /*tag*/ 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE) != MPI_SUCCESS) {
        //   throw Mpi::Error("could not receive finish", mpi);
        // }
        // mpi.receive(overall_start, 0, 0);
        // mpi.receive(overall_finish, 0, 0);
        std::vector<int> range(2, -1);
        mpi.receiveVector(range, 2, 0);
        overall_start = range[0];
        overall_finish = range[1];
      }
    }
    // Asigna los rangos de trabajo a cada proceso
    const int process_start = calculate_start(mpi.rank(), overall_finish
      , mpi.size(), overall_start);
    const int process_finish = calculate_finish(mpi.rank(), overall_finish
      , mpi.size(), overall_start);
    const int process_size = process_finish - process_start;

    // Imprime el rango de trabajo de cada proceso
    std::cout << mpi.getHostname() << ':' << mpi.getProcessNumber()
        << ": range [" << process_start << ", " << process_finish
        << "[ size " << process_size << std::endl;

    // Paralelismo con OpenMP
    #pragma omp parallel default(none) \
      shared(process_start, process_finish, std::cout, mpi)
    {  // NOLINT(whitespace/braces)
      int thread_start = -1;
      int thread_finish = -1;
      #pragma omp for
      for (int index = process_start; index < process_finish; ++index) {
        // do_task(); // En un programa real, aquí se realizaría la tarea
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

// Devuelve el fin del rango de trabajo para un proceso dado
int calculate_finish(int rank, int end, int workers, int begin) {
  return calculate_start(rank + 1, end, workers, begin);
}
