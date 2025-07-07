// Copyright 2024 ECCI-UCR CC-BY-4

#include <unistd.h>
#include <iostream>

#include "Mpi.hpp"

void relay_race(Mpi& mpi, const int stage1_delay, const int stage2_delay);
void run_stage1(Mpi& mpi, const int stage1_delay);
void run_stage2(Mpi& mpi, const int stage2_delay);
void referee(Mpi& mpi);

int main(int argc, char* argv[]) {
  try {
    Mpi mpi(argc, argv);
    // Se necesita las duraciones de cada etapa
    if (mpi.size() >= 3 && argc == 3) {
      // Si se tienen los argumentos correctos, se inicia la carrera de relevos
      relay_race(mpi, atoi(argv[1]), atoi(argv[2]));
    } else if (mpi.rank() == 0) {
      std::cerr << "usage: mpiexec -np n relay_race stage1_msec stage2_msec\n"
        << "n must be even/odd and greater or equals to 3\n";
    }
  } catch (const Mpi::Error& error) {
    std::cerr << "error: " << error.what() << std::endl;
  }
  return 0;
}

void relay_race(Mpi& mpi, const int stage1_delay, const int stage2_delay) {
  // Sincronizar todos los procesos antes de iniciar la carrera
  mpi.barrier();
  if (mpi.rank() == 0) {              // Arbitro
    referee(mpi);
  } else if (mpi.rank() % 2 == 1) {  // Primer corredor de la carrera
    run_stage1(mpi, stage1_delay);
  } else {                           // Segundo corredor de la carrera
    run_stage2(mpi, stage2_delay);
  }
}

// Simulacion de la primera etapa de la carrera
void run_stage1(Mpi& mpi, const int stage1_delay) {
  usleep(1000 * stage1_delay);
  const bool baton = true;
  // Pasar el baston al siguiente corredor
  mpi.send(baton, mpi.rank() + 1);
}

void run_stage2(Mpi& mpi, const int stage2_delay) {
  bool baton = false;
  // Esperar a recibir el baston
  mpi.receive(baton, mpi.rank() - 1);
  usleep(1000 * stage2_delay);
  const int team = mpi.rank() / 2;
  // Avisar al arbitro que el equipo ya termino
  mpi.send(team, 0);
}

void referee(Mpi& mpi) {
  // Calcular cuantos equipos hay
  const int teams = (mpi.size() - 1) / 2;
  // Empezar a medir el tiempo
  const double start = mpi.wtime();
  // Definir la posicion de cada equipo
  for (int place = 1; place <= teams; ++place) {
    int team = -1;
    // Recibir el equipo que termino
    mpi.receive(team, MPI_ANY_SOURCE);
    // Guuardar el tiempo que tardo el equipo en terminar
    const double elapsed = mpi.wtime() - start;
    // Informar de los resultados
    std::cout << "Place " << place << ": team " << team << " in " << elapsed
        << 's' << std::endl;
  }
}
