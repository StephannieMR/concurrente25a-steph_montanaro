// Copyright 2024-2025 ECCI-UCR CC-BY-4
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "Mpi.hpp"

// Longitud máxima del mensaje que se enviará entre procesos
// 70 chars for "Hello from main thread of process i of W on "
constexpr size_t MAX_MSG_LEN = MPI_MAX_PROCESSOR_NAME + 70;

int main(int argc, char* argv[]) {
  try {
    // Inicializa MPI
    Mpi mpi(argc, argv);

    // Imprime mensaje desde el hilo principal
    std::stringstream greet;
    greet << "Hello from main thread of process " << mpi.getProcessNumber()
        << " of " << mpi.getProcessCount() << " on " << mpi.getHostname();

    if (mpi.rank() > 0) {
      // Si no es el proceso 0, envía el mensaje al proceso 0
      mpi.send(greet.str(), 0);
    } else {
      // Si es el proceso 0, imprime su mensaje y recibe los mensajes de los
      // demás
      // Vector para almacenar los mensajes de todos los procesos
      std::vector<std::string> greets(mpi.size());
      greets[0] = greet.str();
      // Guarda su propio mensaje
      // Recibe los mensajes de los demás procesos
      for (int source = 1; source < mpi.size(); ++source) {
        std::string buffer;
        mpi.receive(buffer, MAX_MSG_LEN, source);
        greets[source] = buffer;
      }
      // Imprime los mensajes de todos los procesos
      for (size_t index = 0; index < greets.size(); ++index) {
        std::cout << greets[index] << std::endl;
      }
    }
  } catch (const std::exception& error) {
    std::cerr << "error: " << error.what() << std::endl;
  }
}
