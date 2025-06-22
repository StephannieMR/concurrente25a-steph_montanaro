// Copyright 2024 ECCI-UCR CC-BY-4
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "Mpi.hpp"

// Tamaño máximo del mensaje que se puede enviar o recibir
// 70 chars for "Hello from main thread of process i of W on "
constexpr size_t MAX_MSG_LEN = MPI_MAX_PROCESSOR_NAME + 70;

int main(int argc, char* argv[]) {
  try {
    // Inicializa MPI
    Mpi mpi(argc, argv);

    // Construye el saludo
    std::stringstream greet;
    greet << "Hello from main thread of process " << mpi.getProcessNumber()
        << " of " << mpi.getProcessCount() << " on " << mpi.getHostname();
    // Si no es el proceso 0, envía el saludo
    if (mpi.rank() > 0) {
      mpi.send(greet.str(), 0);
    } else {
        // Si es el proceso 0, imprime su saludo
      std::cout << greet.str() << std::endl;
      // Espera un mensaje de cada proceso
      for (int source = 1; source < mpi.size(); ++source) {
        std::string buffer;
        mpi.receive(buffer, MAX_MSG_LEN);
        // Imprime el mensaje recibido
        std::cout << buffer << std::endl;
      }
    }
  } catch (const std::exception& error) {
    std::cerr << "error: " << error.what() << std::endl;
  }
}
