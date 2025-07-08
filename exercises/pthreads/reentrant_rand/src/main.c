// Copyright 2021-2024 ECCI-UCR CC-BY 4.0
#define _DEFAULT_SOURCE

#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

// Random ----------------------------------------------------------

// GCC values from https://en.wikipedia.org/wiki/Linear_congruential_generator
#define MODULUS 2147483648l
#define MULTIPLIER 1103515245l
#define INCREMENT 12345l

pthread_mutex_t can_access_my_actual = PTHREAD_MUTEX_INITIALIZER;
// int my_actual = 0;

void my_seed(int* my_actual, int seed) {
  // pthread_mutex_lock(&can_access_my_actual);
  // Como cada hilo tiene su propia semilla y no comparten estado
  *my_actual = seed;
  // pthread_mutex_unlock(&can_access_my_actual);
}

// Genera un numero aleatorio entre min y max (incluidos)
int my_rand(int* my_actual, int min, int max) {
  // pthread_mutex_lock(&can_access_my_actual);
  const long next = (MULTIPLIER * *my_actual + INCREMENT) % MODULUS;
  *my_actual = next;
  // pthread_mutex_unlock(&can_access_my_actual);
  return min + next % (max - min);
}

// Test -------------------------------------------------------------

int count = 0;
int* numbers = NULL;
int min = 0;
int max = 0;
size_t threadCount = 0;

void* generate(void* data);

// Tomar argumentos de la linea de comandos
int main(int argc, char* argv[]) {
  count = argc >= 2 ? atoi(argv[1]) : 1;    // num a generar
  min = argc >= 3 ? atoi(argv[2]) : 0;      // valor minimo
  max = argc >= 4 ? atoi(argv[3]) : 100;    // valor maximo
  // const int seed = argc >= 5 ? atoi(argv[4]) : clock() % MODULUS;

  // pthread_mutex_init(&can_access_my_actual, NULL);
  // my_seed(seed);
  numbers = (int*) calloc(count, sizeof(int));
  assert(numbers);
  threadCount = sysconf(_SC_NPROCESSORS_ONLN);
  // Crear un hilo por cada nuemro a generar
  pthread_t* threads = malloc(threadCount * sizeof(pthread_t));
  for (size_t index = 0; index < threadCount; ++index) {
    pthread_create(&threads[index], NULL, generate, (void*)index);
  }

  for (size_t index = 0; index < threadCount; ++index) {
    pthread_join(threads[index], NULL);
  }
  // pthread_mutex_destroy(&can_access_my_actual);

  for (int index = 0; index < count; ++index) {
    printf("%d\n", numbers[index]);
  }

  free(numbers);
  free(threads);
  return EXIT_SUCCESS;
}

void* generate(void* data) {
  size_t rank = (size_t)data;
  int my_actual = 0;
  my_seed(&my_actual, rank);
  // Dividir el trabajo entre los hilos
  for (int index = rank; index < count; index += threadCount) {
    numbers[index] = my_rand(&my_actual, min, max);
  }
  return NULL;
}
