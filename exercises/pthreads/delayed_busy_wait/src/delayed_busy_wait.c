// Copyright 2021 Jeisson Hidalgo <jeisson.hidalgo@ucr.ac.cr> CC-BY 4.0

#define _XOPEN_SOURCE 500
#define _POSIX_C_SOURCE 199506L

#include <assert.h>
#include <inttypes.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

// thread_shared_data_t
typedef struct shared_data {
  // El tiempo de espera es lo usa todos los datos y no necsita cambiar
  uint64_t next_thread;
  uint64_t thread_count;
  useconds_t delay;  // Tambien podria ser unsiged
} shared_data_t;

// thread_private_data_t
typedef struct private_data {
  uint64_t thread_number;  // rank
  shared_data_t* shared_data;
  // Cada hilo debe tener su propia semila, por lo que se usa mem privada
  unsigned seed;
} private_data_t;

/**
 * @brief ...
 */
void* greet(void* data);
int create_threads(shared_data_t* shared_data);

// procedure main(argc, argv[])
int main(int argc, char* argv[]) {
  int error = EXIT_SUCCESS;
  // create thread_count as result of converting argv[1] to integer
  // thread_count := integer(argv[1])
  uint64_t thread_count = sysconf(_SC_NPROCESSORS_ONLN);
  if (argc >= 2) {
    if (sscanf(argv[1], "%" SCNu64, &thread_count) == 1) {
    } else {
      fprintf(stderr, "Error: invalid thread count\n");
      return 11;
    }
  }

  useconds_t delay = 50;
  if (argc >= 3) {
    if (sscanf(argv[2], "%u", &delay) != 1) {
      fprintf(stderr, "Error: invalid delay in microseconds\n");
      return 12;
    }
  }

  shared_data_t* shared_data = (shared_data_t*)calloc(1, sizeof(shared_data_t));
  if (shared_data) {
    shared_data->next_thread = 0;
    shared_data->thread_count = thread_count;
    shared_data->delay = delay;

    struct timespec start_time, finish_time;
    clock_gettime(CLOCK_MONOTONIC, &start_time);

    error = create_threads(shared_data);

    clock_gettime(CLOCK_MONOTONIC, &finish_time);
    double elapsed_time = finish_time.tv_sec - start_time.tv_sec +
      (finish_time.tv_nsec - start_time.tv_nsec) * 1e-9;

    printf("Execution time: %.9lfs\n", elapsed_time);

    free(shared_data);
  } else {
    fprintf(stderr, "Error: could not allocate shared data\n");
    return 12;
  }
  return error;
}  // end procedure


int create_threads(shared_data_t* shared_data) {
  int error = EXIT_SUCCESS;
  // for thread_number := 0 to thread_count do
  pthread_t* threads = (pthread_t*)
    malloc(shared_data->thread_count * sizeof(pthread_t));
  private_data_t* private_data = (private_data_t*)
    calloc(shared_data->thread_count, sizeof(private_data_t));
  if (threads && private_data) {
    for (uint64_t thread_number = 0; thread_number < shared_data->thread_count
        ; ++thread_number) {
      private_data[thread_number].thread_number = thread_number;
      private_data[thread_number].shared_data = shared_data;
      // create_thread(greet, thread_number)
      error = pthread_create(&threads[thread_number], /*attr*/ NULL, greet
        , /*arg*/ &private_data[thread_number]);
      if (error == EXIT_SUCCESS) {
      } else {
        fprintf(stderr, "Error: could not create secondary thread\n");
        error = 21;
        break;
      }
    }

    // print "Hello from main thread"
    printf("Hello from main thread\n");

    for (uint64_t thread_number = 0; thread_number < shared_data->thread_count
        ; ++thread_number) {
      pthread_join(threads[thread_number], /*value_ptr*/ NULL);
    }

    free(private_data);
    free(threads);
  } else {
    fprintf(stderr, "Error: could not allocate %" PRIu64 " threads\n"
      , shared_data->thread_count);
    error = 22;
  }

  return error;
}

// Tambien se puede definir desde la linea de comandos
// Igual a las que estan a principio del codigo
// #define RANDOM_SLEEP

// procedure greet:
void* greet(void* data) {
  assert(data);
  private_data_t* private_data = (private_data_t*) data;
  shared_data_t* shared_data = private_data->shared_data;
  // Podria estar declarada directamente aqui y el hilo principal no tendria
  // acceso.
  // Si dejo la semilla como el numero de hilo, tendria siempre los mismos resl
  // Si le agrego solo el tiempo tambien puede pasar que siempre sean los mismos
  private_data->seed = time(NULL) + clock() + private_data->thread_number;

  // Wait until it is my turn
  // SIntesis de la espera activa, en realidad puede estar camuflada
  // usleep -> Espera activa con retraso
  while (shared_data->next_thread < private_data->thread_number) {
    // delayed busy-waiting
    // Compilacion condicional
    // Pre porcesador de c '#', instruccion para el preprocesador
    // ifdef pregnta si hay una constante o macro para el preprocesador
    // PEguntar si el simbolo esta definida
  #ifdef RANDOM_SLEEP
    // Espera activa con retraso constante
    // No hay condicion de carrera porque seed es privada
    const useconds_t delay = rand_r(&private_data->seed) % shared_data->delay;
    printf("    %" PRId64 ": ramdon sleep %uus\n", private_data->thread_number,
        delay);

  #else
    const useconds_t delay = shared_data->delay;
    printf("    %" PRId64 ": constant sleep %uus\n",
      private_data->thread_number, delay);
  #endif
     usleep(shared_data->delay);

    // Espera activa con retraso pseudoaleatoria
  }  // end while

  // print "Hello from secondary thread"
  printf("Hello from secondary thread %" PRIu64 " of %" PRIu64 "\n"
    , private_data->thread_number, shared_data->thread_count);

  // Allow subsequent thread to do the task
  ++shared_data->next_thread;

  return NULL;
}  // end procedure
