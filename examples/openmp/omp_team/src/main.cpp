// Copyright 2024 ECCI-UCR CC-BY 4.0
#include <omp.h>
#include <iostream>

// Funcion que simula un trabajo pesado
void heavy_task() {
}

int main(int argc, char* argv[]) {
  // Si el usuario agrega un documento se usa como cantidad de hilos
  // Si no se expecifica, se utiliza los maximos disponibles
  const int thread_count = argc == 2 ? ::atoi(argv[1]) : omp_get_max_threads();

  // Parte importante, crea una region paralela, todo lo que este entre estos {}
  // se ejecuta concurrentemente entre varios hilos
  // num_thread(thread_count) = numeros de hilos a usar
  // default(none) = es para declarar cuales variables se comparten y cuales no
  // shared(std:cout) = la salidad es compartida por todos los hilos
  // firstprivate(thread_count) = cada hilo tiene una copia de thread_count

  #pragma omp parallel num_threads(thread_count) \
    default(none) shared(std::cout) firstprivate(thread_count)
    {  // NOLINT(whitespace/braces)
    // Todos los hilos ejecutan la tarea
    heavy_task();

    // Esta seccion marcada con critica significa que solo un hilo puede
    // ingresar, similar a un mutex, evita condiciones de carrera
    #pragma omp critical(stdout)
    // omp_get_thread_num() es el ID del hilo
    std::cout << "Hello from secondary thread " << omp_get_thread_num()
      << " of " << thread_count << std::endl;
  }

  std::cout << "Hello from main thread" << std::endl;
}
