// Copyright 2024-2025 ECCI-UCR CC-BY-4
#include <iostream>

#include "Mpi.hpp"

int main(int argc, char* argv[]) {
  try {
    // Inicializa MPI
    Mpi mpi(argc, argv);
    // Semáforo de impresión para evitar que múltiples procesos impriman al
    // mismo tiempo
    bool can_print = false;
    if (mpi.rank() > 0) {
      // Espera a que el proceso anterior permita imprimir
      mpi.receive(can_print, mpi.rank() - 1);
    }
    // Imprime el mensaje de bienvenida
    std::cout << "Hello from main thread of process " << mpi.getProcessNumber()
        << " of " << mpi.getProcessCount() << " on " << mpi.getHostname()
        << std::endl;
    // Permite que el siguiente proceso imprima
    if (mpi.rank() < mpi.size() - 1) {
      can_print = true;
      mpi.send(can_print, mpi.rank() + 1);
    }
  } catch (const std::exception& error) {
    std::cerr << "error: " << error.what() << std::endl;
  }
}
