// Copyright 2021 Jeisson Hidalgo-Cespedes <jeisson.hidalgo@ucr.ac.cr> CC-BY-4
// Simulates a producer and a consumer that share a unbounded buffer

#include <stdlib.h>
#include <stdio.h>

// Este main lo que hace es instanciar una simulacion
// Objeto controlador, usa registors opacos
#include "simulation.h"

int main(int argc, char* argv[]) {
  int error = EXIT_SUCCESS;
  // Crear la simulacion
  simulation_t* simulation = simulation_create();
  if (simulation) {
    // Si se pudo crear, mandarla a correr
    error = simulation_run(simulation, argc, argv);
    // Limpiar
    simulation_destroy(simulation);
  } else {
    fprintf(stderr, "error: could not allocate simulation\n");
    error = EXIT_FAILURE;
  }
  return error;
}
