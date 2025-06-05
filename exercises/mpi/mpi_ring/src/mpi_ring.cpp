// Copyright 2021 Jeisson Hidalgo <jeisson.hidalgo@ucr.ac.cr> CC-BY 4.0

#include <mpi.h>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <sstream>

// DistributedExeption(process_number, exception_code, msg)
#define fail(msg) throw std::runtime_error(msg)

void greet(int process_number, int process_count, const char* process_hostname);

int main(int argc, char* argv[]) {
  int error = EXIT_SUCCESS;
  if (MPI_Init(&argc, &argv) == MPI_SUCCESS) {
    int process_number = -1;
    MPI_Comm_rank(MPI_COMM_WORLD, &process_number);

    int process_count = -1;
    MPI_Comm_size(MPI_COMM_WORLD, &process_count);

    char process_hostname[MPI_MAX_PROCESSOR_NAME] = { '\0' };
    int hostname_length = -1;
    MPI_Get_processor_name(process_hostname, &hostname_length);

    try {
      greet(process_number, process_count, process_hostname);
    } catch (const std::runtime_error& exception) {
      std::cerr << "error: " << exception.what() << std::endl;
      error = EXIT_FAILURE;
    }

    MPI_Finalize();
  } else {
    std::cerr << "error: could not init MPI" << std::endl;
    error = EXIT_FAILURE;
  }
  return error;
}

void greet(int process_number, int process_count, const char* process_hostname) {
  // Verifica que haya exactamente 4 procesos
  if (process_count != 4) {
    if (process_number == 0) {
      std::cerr << "Este programa requiere exactamente 4 procesos." << std::endl;
    }
    MPI_Abort(MPI_COMM_WORLD, 1);
  }

  // Genera número aleatorio distinto en cada proceso
  std::srand(static_cast<unsigned>(time(nullptr)) + process_number);
  int my_value = std::rand() % 100;
  int total_sum = my_value;

  const int previous_process = (process_number + process_count - 1) % process_count;
  const int next_process = (process_number + 1) % process_count;

  int received_value = 0;

  std::ostringstream oss;

  oss << "[Proceso " << process_number << "] Valor generado: " << my_value
            << " (en " << process_hostname << ")" << std::endl;

  // Comunicación circular para compartir valores
  for (int i = 0; i < process_count - 1; ++i) {
    // Envía el valor actual al siguiente proceso
    if (MPI_Send(&my_value, 1, MPI_INT, next_process, 0, MPI_COMM_WORLD) != MPI_SUCCESS) {
      fail("could not send value");
    }

    oss << "[Proceso " << process_number << "] Valor enviado: " << my_value
            << " (en " << process_hostname << ")" << std::endl; 

    // Recibe valor del proceso anterior
    if (MPI_Recv(&received_value, 1, MPI_INT, previous_process, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE) != MPI_SUCCESS) {
      fail("could not receive value");
    }

    oss << "[Proceso " << process_number << "] Valor recibido: " << received_value
            << " (en " << process_hostname << ")" << std::endl;

    // Acumula y actualiza el valor a reenviar
    total_sum += received_value;
    my_value = received_value;

  }

  // Imprime resultado final
  oss << "Proceso " << process_number << " en " << process_hostname
            << " tiene suma total = " << total_sum << std::endl;

  std::cout << oss.str() << std::flush;
} 
