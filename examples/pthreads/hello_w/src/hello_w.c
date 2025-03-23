// Copyright 2021 Jeisson Hidalgo <jeisson.hidalgo@ucr.ac.cr> CC-BY 4.0

#include <assert.h>
#include <inttypes.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/**
 * @brief Función que imprime un saludo desde un hilo secundario.
 * @param data El identificador del hilo, recibido como argumento.
 * @return Retorna NULL al finalizar la ejecución del hilo.
 */
void* greet(void* data);
int create_threads(uint64_t thread_count);

// procedure main(argc, argv[])
int main(int argc, char* argv[]) {
  // Pre porcesador, procesador condicional, depende de true o false
  #if 0
  // Imprime los argumentos (argv[0], argv[1] ...)
  // La '' NO interpone variables, la "" SI interpone variables
    for (int index = 0; index < argc; ++index) {
      printf("argv[%d] = '%s'\n", index, argv[index]);
    }
    return 0;
  #endif

  int error = EXIT_SUCCESS;
  // create thread_count as result of converting argv[1] to integer
  // thread_count := integer(argv[1])
  // Evitar usar long porque genera problemas
  // long thread_count = strol(argv[1])  // Programacion no generica
  // Mejor usar scaner para convertir como si vienera de entrada estandar
  uint64_t thread_count = sysconf(_SC_NPROCESSORS_ONLN);
  // ES decir que hay al menos 2 elementos en el arreglo argv
  if (argc == 2) {
    // Si esto dio 1 me dieron un numero valido par also hilos
    // gdb (depurador) para encontrar los problemas, tambien se peude usar asan
    // Hay que revisar que la memoria (pos arreglo) exista
    if (sscanf(argv[1], "%" SCNu64, &thread_count) == 1) {
    } else {
      // Error en caso de que el número de hilos no sea válido
      fprintf(stderr, "Error: invalid thread count\n");
      return 11;
    }
  }

  // Para mas orden se crea un subrutina para la careación de  hilos
  error = create_threads(thread_count);
  return error;
}  // end procedure


int create_threads(uint64_t thread_count) {
  int error = EXIT_SUCCESS;
  // for thread_number := 0 to thread_count do
  // Crear un arreglo dinámico de identificadores de hilos (pthread_t)
  pthread_t* threads = (pthread_t*) malloc(thread_count * sizeof(pthread_t));
  if (threads) {
    for (uint64_t thread_number = 0; thread_number < thread_count
      // Crear un hilo, lama greet y pasarle el número del hilo como argumento
        ; ++thread_number) {
      // create_thread(greet, thread_number)
      error = pthread_create(&threads[thread_number], /*attr*/ NULL, greet
        , /*arg*/ (void*) thread_number);
      if (error == EXIT_SUCCESS) {
      } else {
        fprintf(stderr, "Error: could not create secondary thread\n");
        error = 21;
        break;
      }
    }

    // print "Hello from main thread"
    printf("Hello from main thread\n");

     // Esperar a que todos los hilos secundarios terminen
    for (uint64_t thread_number = 0; thread_number < thread_count
        ; ++thread_number) {
      pthread_join(threads[thread_number], /*value_ptr*/ NULL);
    }

  // Liberar la memoria asignada para los hilos
    free(threads);
  } else {
    fprintf(stderr, "Error: could not allocate %" PRIu64 " threads\n"
      , thread_count);
    error = 22;
  }

  return error;
}

// procedure greet:
void* greet(void* data) {
  // assert(data);
  // No se peude cambiar la interfaz de pthread
  // Se hace el cast de data a uint64_t
  const uint64_t rank = (uint64_t) data;
  // print "Hello from secondary thread"
  printf("Hello from secondary thread %" PRIu64 "\n", rank);
  return NULL;
}  // end procedure

/**
 * Nota: El orden de los mensajes puede variar en cada ejecución debido a la
 * concurrencia. Los hilos secundarios se ejecutan de manera
 * independiente del hilo principal y entre ellos mismos,
 * lo que significa que la salida puede no ser secuencial.
 */
