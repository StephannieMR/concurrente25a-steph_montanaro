// Copyright 2021 Jeisson Hidalgo <jeisson.hidalgo@ucr.ac.cr> CC-BY 4.0

#include <mpi.h>
#include <iostream>
#include <sstream>


int main(int argc, char* argv[]) {
  // Esto permite que los procesos MPI se comuniquen entre sí
  if (MPI_Init(&argc, &argv) == MPI_SUCCESS) {
    // Variable para almacenar el número de este proceso (rango)
    int process_number = -1;
    // Obtener el rango del proceso dentro del comunicador global
    MPI_Comm_rank(MPI_COMM_WORLD, &process_number);
    // Variable para el número total de procesos que se están ejecutando
    int process_count = -1;
    // Obtener la cantidad total de procesos
    MPI_Comm_size(MPI_COMM_WORLD, &process_count);
    // Arreglo para almacenar el nombre del procesador (host) donde se ejecuta
    // este proceso
    char process_hostname[MPI_MAX_PROCESSOR_NAME] = { '\0' };
    int hostname_length = -1;
    // Obtener el nombre del procesador y su longitud
    MPI_Get_processor_name(process_hostname, &hostname_length);
    // Crear un flujo de salida en memoria para construir el mensaje completo
    // antes de imprimir
    std::ostringstream out;
    // Construir el mensaje con la información del proceso
    out << "Hello from main thread of process " << process_number
    << " of " << process_count << " on " << process_hostname << std::endl;
    // Imprimir
    std::cout << out.str();

    // Finalizar el entorno MPI (libera recursos y sincroniza procesos)
    MPI_Finalize();
  } else {
    // Si no se pudo inicializar MPI, mostrar un mensaje de error
    std::cerr << "error: could not init MPI" << std::endl;
  }
  return 0;
}
