// Copyright 2024-2025 ECCI-UCR CC-BY-4
#include <unistd.h>
#include <iostream>

#include "Mpi.hpp"

// Funcion para jugar al ping pong entre dos procesos MPI
void play_ping_pong(Mpi& mpi, const long delay);

int main(int argc, char* argv[]) {
  try {
    // Initializar MPI
    Mpi mpi(argc, argv);
    const long delay = argc >= 2 ? std::stol(argv[1]) : 500;  // milliseconds
    // Verificar que se ejecuta con dos procesos
    if (mpi.size() == 2) {
    // Si se ejecuta con dos procesos, iniciar el juego de ping pong
      play_ping_pong(mpi, delay);
    } else if (mpi.rank() == 0) {
      // si se ejecuta con más de dos procesos, mostrar un mensaje de error
      std::cerr << "Error: only two processes can play ping pong\n";
      std::cerr << "Usage: mpiexec -np 2 bin/mpi_ping_pong\n";
    }

  } catch (const Mpi::Error& error) {
    std::cerr << "error: " << error.what() << std::endl;
  }
  return 0;
}

void play_ping_pong(Mpi& mpi, const long delay) {
  // Variable para contar el número de "servicios" (pases) del ping pong
  long ball = 0;
  // El otro proceso es el que no es el actual
  const int other = 1 - mpi.rank();
  // El primer proceso (rank 0) inicia el juego enviando el primer "servicio"
  if (mpi.rank() == 0) {
    mpi.send(++ball, other);
  }
  // Mientras que el juego esté en curso, recibir y enviar la pelota
    while (true) {
        mpi.receive(ball, other);
        // Imprimir el número de servicio
        std::cout << mpi.rank() << " serves " << ++ball << std::endl;
        // simular un retraso en el envío
        usleep(delay * 1000);  // Convert milliseconds to microseconds
        // Enviar la pelota al otro proceso
        mpi.send(ball, other);
    }
}
