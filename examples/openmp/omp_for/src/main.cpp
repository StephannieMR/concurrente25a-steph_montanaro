// Copyright 2024 ECCI-UCR CC-BY 4.0
#include <omp.h>
#include <iostream>

// Simula un trabajo pesado
bool heavy_task() {
  return false;
}

int main(int argc, char* argv[]) {
  // Primer parametroc es la cantidad de hilos, si no se dice se usa 1
  const int thread_count = argc >= 2 ? ::atoi(argv[1]) : 1;
  // Cantidad de iteraciones, si no es especifica se usa las cantidad de hilos
  const int iteration_count = argc >= 3 ? ::atoi(argv[2]) : thread_count;

  // Paralizacion con un ciclo for, lo que crea un equipo de hilos que se van a
  // repartir lo que esta dentro del bloque paralelo
  // num_thread(thread_count) = numeros de hilos a usar
  // schedule(runtime) = controla como se reparten las iteraciones los hilos,
  // runtime no define la estrategia y permite que se configure.
  // default(none) = es para declarar cuales variables se comparten y cuales no
  // iteration_count, thread_count son compartidas entre todos los hilos
  #pragma omp parallel for num_threads(thread_count) schedule(runtime) \
    default(none) shared(std::cout, iteration_count, thread_count)
  for (int iteration = 0; iteration < iteration_count; ++iteration) {
    // Trabajo pesado
    if (!heavy_task()) {
      // break;
    }
    // Se proteje la salida estandar para que solo entre un hilo a la vez
    #pragma omp critical(print)
    std::cout << omp_get_thread_num() << '/' << thread_count
      << ": iteration " << iteration << '/' << iteration_count << std::endl;
  }
}
