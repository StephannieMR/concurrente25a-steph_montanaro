// Copyright 2021 Jeisson Hidalgo <jeisson.hidalgo@ucr.ac.cr> CC-BY 4.0

#include <assert.h>
#include <inttypes.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

// Registro de memoria (como una clase en c++) o RECORD
// Un registro es una region continua de memoria que puede alojar campos de 
// distinto tipo.
// Formas de Records: structure, union, class
// Una union son un monton de campos pero solo se aloja el de la mas grande
// La clase es un azucar sintactico que fuciona el struct con la subrutina
// thread_private_data_t
// Estilo de C++
typedef struct private_data {
  uint64_t thread_number;  // rank
  uint64_t thread_count;
  struct private_data* next;  // struct diferencia de los primitivos 
} private_data_t;
// El struct es parecido a decir que exite un nuevo tipo de dato

/**
 * @brief ...
 */
void* greet(void* data);
int create_threads(uint64_t thread_count);

// procedure main(argc, argv[])
int main(int argc, char* argv[]) {
  int error = EXIT_SUCCESS;
  // create thread_count as result of converting argv[1] to integer
  // thread_count := integer(argv[1])
  uint64_t thread_count = sysconf(_SC_NPROCESSORS_ONLN);
  if (argc == 2) {
    if (sscanf(argv[1], "%" SCNu64, &thread_count) == 1) {
    } else {
      fprintf(stderr, "Error: invalid thread count\n");
      // echo $?  para ver los codigo de error, si es 0 entonces todo esta bien
      // Es mejor practica tener un encabezado con constantes de los errores
      // Rutina 1, error 1
      return 11;
    }
  }


  error = create_threads(thread_count);
  return error;
}  // end procedure


int create_threads(uint64_t thread_count) {
  int error = EXIT_SUCCESS;
  // for thread_number := 0 to thread_count do
  pthread_t* threads = (pthread_t*) malloc(thread_count * sizeof(pthread_t));
  // calloc llama a malloc e inicializa los valores en 0
  private_data_t* private_data = (private_data_t*)
    calloc(thread_count, sizeof(private_data_t));
  if (threads && private_data) {
    for (uint64_t thread_number = 0; thread_number < thread_count
        ; ++thread_number) {
      // Por el calloc todo se inicia en 0, por lo que hay que cambiarlo a index
      private_data[thread_number].thread_number = thread_number;
      private_data[thread_number].thread_count = thread_count;
      // create_thread(greet, thread_number)
      // Se pasa la direccion de memoria de ese registro
      // Se poderia usar aritmetica de punteros en lugar de indexacion
      error = pthread_create(&threads[thread_number], /*attr*/ NULL, greet
        , /*arg*/ &private_data[thread_number]);
      if (error == EXIT_SUCCESS) {
      } else {
        fprintf(stderr, "Error: could not create secondary thread\n");
        // Rutina 2, error 1
        error = 21;
        break;
      }
    }

    // print "Hello from main thread"
    printf("Hello from main thread\n");

    for (uint64_t thread_number = 0; thread_number < thread_count
        ; ++thread_number) {
      pthread_join(threads[thread_number], /*value_ptr*/ NULL);
    }

    // La memoria dinamica se libera en el orden inverso de la que se crea
    free(private_data);
    free(threads);
  } else {
    fprintf(stderr, "Error: could not allocate %" PRIu64 " threads\n"
      , thread_count);
    //Rutina 2, error 2
    error = 22;
  }

  return error;
}

// procedure greet:
/* pthread impone pasar in void*, pero en el pseudo se dijo que se queria pasar
el numero del hilo actual y cuantos hilos trabajan con el, una forma de hacerlo
es con un arreglo, pero te obligan a que sean datos del mismo tipo
(mismo tamaño),por lo que el codigo no se hace escalable.
Lo mejor es usar un registro
*/

void* greet(void* data) {
  // assert(data);
  // Recuperar la direccion de memoria
  private_data_t* private_data = (private_data_t*) data;
  // print "Hello from secondary thread"
  // 2 formas de usar los campos
  // La primera es desreferenciando el puntero
  // Un azucar sintactico que se parece mas a c++
  printf("Hello from secondary thread %" PRIu64 " of %" PRIu64 "\n"
    , (*private_data).thread_number, private_data->thread_count);
  return NULL;
}  // end procedure

/**
 * Memoria privada: 
 * Es memoria que unos hilos tine y otros no, los cambios que se hagan solo
 * afecta a uno y no a los demas
 */