// Copyright <year> <You>
#include <assert.h>
#include <stdbool.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

// Estructura para datos compartidos entre todos los hilos
typedef struct {
  int pinata_hits;  // Contador de golpes restantes de la piñata
  bool pinata_broken;  // Indica si la piñata ya fue rota
  int breaker_id;  // ID del hilo que rompio la piñata
  pthread_mutex_t* can_hit;  // Mutex para proteger acceso a datos compartidos
  uint64_t thread_count;  // Cantidad total de hilos
} shared_data_t;

// Estructura para datos de cada hilo
typedef struct {
  int thread_id;  // ID del hilo
  int hits;  // Cantidad de golpes dados por este hilo
  shared_data_t* shared;  // Puntero a los datos compartidos
} thread_data_t;

void* hit_pinata(void* arg);
int create_threads(shared_data_t* shared_data);

int main(int argc, char* argv[]) {
  if (argc != 3) {
    fprintf(stderr, "Usage: %s <thread_team> <pinata_strength>\n", argv[0]);
    return 11;
  }

  // Procesar argumentos
  uint64_t thread_count;
  int pinata_strength;
  // Si la cantidad de hilos invalida
  if (sscanf(argv[1], "%" SCNu64, &thread_count) != 1 || thread_count <= 0) {
    fprintf(stderr, "Error: invalid thread count\n");
    return 12;
  }

  // Si la fuerza de la piñata invalida
  if (sscanf(argv[2], "%d", &pinata_strength) != 1 || pinata_strength <= 0) {
    fprintf(stderr, "Error: invalid pinata strength\n");
    return 13;
  }
  shared_data_t* shared_data = (shared_data_t*)calloc(1, sizeof(shared_data_t));
  if (!shared_data) {
    fprintf(stderr, "Error: could not allocate shared data\n");
    return 13;
  }

  shared_data->pinata_hits = pinata_strength;
  shared_data->pinata_broken = false;
  shared_data->breaker_id = -1;
  shared_data->thread_count = thread_count;

  shared_data->can_hit = malloc(sizeof(pthread_mutex_t));
  if (!shared_data->can_hit) {
    fprintf(stderr, "Error: could not allocate memory for mutex\n");
    free(shared_data);
    return 14;
  }

  if (pthread_mutex_init(shared_data->can_hit, NULL) != EXIT_SUCCESS) {
    fprintf(stderr, "Error: could not init mutex\n");
    free(shared_data->can_hit);
    free(shared_data);
    return 15;
  }

  int error = create_threads(shared_data);

  pthread_mutex_destroy(shared_data->can_hit);
  free(shared_data->can_hit);
  free(shared_data);
  return error;
}

// Funcion para crear y manejar los hilos
int create_threads(shared_data_t* shared_data) {
  int error = EXIT_SUCCESS;
  // Asignar memoria para los hilos y datos privados
  pthread_t* threads = (pthread_t*)malloc(shared_data->thread_count *
    sizeof(pthread_t));
  thread_data_t* thread_data = (thread_data_t*)calloc(shared_data->thread_count,
    sizeof(thread_data_t));
  if (threads && thread_data) {
    // Crear cada hilo
    for (uint64_t thread_id = 0; thread_id < shared_data->thread_count;
      ++thread_id) {
      thread_data[thread_id].thread_id = thread_id;
      thread_data[thread_id].hits = 0;
      thread_data[thread_id].shared = shared_data;
      error = pthread_create(&threads[thread_id], NULL, hit_pinata,
        &thread_data[thread_id]);
      if (error != EXIT_SUCCESS) {
          fprintf(stderr, "Error: could not create thread %" PRIu64 "\n",
            thread_id);
          error = 21;
          break;
      }
    }
    // Esperar a que todos los hilos terminen
    for (uint64_t thread_id = 0; thread_id < shared_data->thread_count;
      ++thread_id) {
      pthread_join(threads[thread_id], NULL);
    }
    // Liberar memoria
    free(thread_data);
    free(threads);
  } else {
    fprintf(stderr,
      "Error: could not allocate memory for %" PRIu64 "threads\n",
      (uint64_t)shared_data->thread_count);
    error = 22;
  }
  return error;
}

/**
 * En este caso, el hilo 0 tiene una ventaja significativa porque es el primero
 * en ejecutarse y adquirir el mutex. En sistemas operativos modernos,
 * el scheduler tiende a favorecer al hilo que ya esta ejecutándose y tiene la
 * CPU antes de cambiar al siguiente, sin embargo, si se corre reiteradamente el
 * programa si se puede notar que otro hilo (normalmente el 1) tambien llega a
 * golpear la piñata, tambien depende mucho de la resistencia de la piñata, pues
 * entre mas grande sea este dato (5000 o mayor) mas distribuidos son los golpes
 */
void* hit_pinata(void* arg) {
  thread_data_t* data = (thread_data_t*)arg;
  shared_data_t* shared = data->shared;
  bool i_broke_it = false;
  while (true) {
      // Bloquear el mutex para acceder a recursos compartidos
      pthread_mutex_lock(shared->can_hit);
      // Verificar si la piñata ya está rota
      if (shared->pinata_hits <= 0 || shared->pinata_broken) {
          pthread_mutex_unlock(shared->can_hit);
          break;
      }
      // Dar un golpe a la piñata
      shared->pinata_hits--;
      data->hits++;
      // Verificar si este golpe rompió la piñata
      if (shared->pinata_hits <= 0) {
          shared->pinata_broken = true;
          shared->breaker_id = data->thread_id;
          i_broke_it = true;
      }
      // Liberar el mutex inmediatamente
      pthread_mutex_unlock(shared->can_hit);
  }
  // Mostrar los resultados
  printf("Thread %d/%ld: %d hits%s\n",
         data->thread_id,
         shared->thread_count,
         data->hits,
         i_broke_it ? ", I broke the pinata" : "");
  return NULL;
}
