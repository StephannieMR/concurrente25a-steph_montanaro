// Copyright 2024 Jeisson Hidalgo <jeisson.hidalgo@ucr.ac.cr> CC-BY 4.0
#define _XOPEN_SOURCE 500

#include <assert.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "ethread.h"

struct shared_data {
  useconds_t max_duration;  // microseconds
  // Crear un semaforo por tarea
  sem_t walls_ready;
  sem_t exterior_plumbing_ready;
  sem_t roof_ready;
  sem_t exterior_painting_ready;
  sem_t interior_plumbing_ready;
  sem_t electrical_installation_ready;
  sem_t interior_painting_ready;
  sem_t floor_ready;
  // Se podrian crear estos semaforos, peor no son necesarios porque son las
  // tareas del final
  // sem_t exterior_finishes_ready;
  // sem_t interior_finishes_ready;
};

int do_concurrent_tasks(struct shared_data* shared);
void* walls(void* data);
void* exterior_plumbing(void* data);
void* roof(void* data);
void* exterior_painting(void* data);
void* interior_plumbing(void* data);
void* electrical_installation(void* data);
void* exterior_finishes(void* data);
void* interior_painting(void* data);
void* floors(void* data);
void* interior_finishes(void* data);

int main(int argc, char* argv[]) {
  int error = EXIT_SUCCESS;
  // Se inicializa la memoria compartida
  struct shared_data* shared = (struct shared_data*)
      calloc(1, sizeof(struct shared_data));
  assert(shared);
  if (argc == 2 && sscanf(argv[1], "%u", &shared->max_duration) == 1 &&
      shared->max_duration) {
    // Recibe el tiempo maximo de duracion por tarea desde la linea de comando
    // Si no se ingresa nada se toma como ARGS = 1000000
    srand48(time(NULL) + clock());
    // Se inicializan los semaforos
    // El semaforo se sincroniza con otros semaforos? No=0
    // Con que valor inicia el semaforo? No=0
    sem_init(&shared->walls_ready, 0, 0);
    sem_init(&shared->exterior_plumbing_ready, 0, 0);
    sem_init(&shared->roof_ready, 0, 0);
    sem_init(&shared->exterior_painting_ready, 0, 0);
    sem_init(&shared->interior_plumbing_ready, 0, 0);
    sem_init(&shared->electrical_installation_ready, 0, 0);
    // sem_init(&shared->exterior_finishes_ready, 0, 0);
    sem_init(&shared->interior_painting_ready, 0, 0);
    sem_init(&shared->floor_ready, 0, 0);
    // sem_init(&shared->interior_finishes_ready, 0, 0);

    // Se ejecutan las tareas de manera sincronizada
    do_concurrent_tasks(shared);
    // Se destruyen todos los semaforos cuando se terminan de usar
    sem_destroy(&shared->walls_ready);
    sem_destroy(&shared->exterior_plumbing_ready);
    sem_destroy(&shared->roof_ready);
    sem_destroy(&shared->exterior_painting_ready);
    sem_destroy(&shared->interior_plumbing_ready);
    sem_destroy(&shared->electrical_installation_ready);
    // sem_destroy(&shared->exterior_finishes_ready);
    sem_destroy(&shared->interior_painting_ready);
    sem_destroy(&shared->floor_ready);
    // sem_destroy(&shared->interior_finishes_ready);
  } else {
    fprintf(stderr, "Usage: building_tasks max_microseconds_duration\n");
    error = EXIT_FAILURE;
  }
  free(shared);
  return error;
}

int do_concurrent_tasks(struct shared_data* shared) {
  // Equipo de memoria compartida
  // Reserva memoria para los 11 hilos, pero no los inicia
  struct thread_team* team = reserve_threads(11, shared);
  assert(team);
  // Crear cada hilo
  add_thread(team, walls);
  add_thread(team, exterior_plumbing);
  add_thread(team, roof);
  add_thread(team, exterior_painting);
  add_thread(team, interior_plumbing);
  add_thread(team, electrical_installation);
  add_thread(team, exterior_finishes);
  add_thread(team, interior_painting);
  add_thread(team, floors);
  add_thread(team, interior_finishes);
  // Espera a que todos los hilos terminen
  join_threads(team);
  return EXIT_SUCCESS;
}

void* walls(void* data) {
  // Obtener los datos compartidos
  struct shared_data* shared = (struct shared_data*) get_shared_data(data);
  //  puts imprime una cadena de texto en la consola y un salto de línea
  puts("1.2 walls start");
  assert(shared);
  // La tarea dura una cantidad aleatoria de tiempo
  usleep(lrand48() % shared->max_duration);
  puts("1.2 walls finish");
  // Se avisa que la tarea termino
  sem_post(&shared->walls_ready);  // Aviso para plomeria exterior
  sem_post(&shared->walls_ready);  // Aviso para techo
  return NULL;
}

void* exterior_plumbing(void* data) {
  // Obtener los datos compartidos
  struct shared_data* shared = (struct shared_data*) get_shared_data(data);
  // Espera el aviso de obra gris
  sem_wait(&shared->walls_ready);
  puts("2.1 exterior plumbing start");
  // La tarea dura una cantidad aleatoria de tiempo
  usleep(lrand48() % shared->max_duration);
  puts("2.1 exterior plumbing finish");
  /// Se avisa que la tarea termino
  sem_post(&shared->exterior_plumbing_ready);  // Aviso para pintura exterior
  sem_post(&shared->exterior_plumbing_ready);  // Aviso para plomeria interior
  return NULL;
}

void* roof(void* data) {
  // Obtener los datos compartidos
  struct shared_data* shared = (struct shared_data*) get_shared_data(data);
  // Espera el aviso de obra gris
  sem_wait(&shared->walls_ready);
  puts("2.3 roof start");
  // La tarea dura una cantidad aleatoria de tiempo
  usleep(lrand48() % shared->max_duration);
  puts("2.3 roof finish");
  // Se avisa que la tarea termino
  sem_post(&shared->roof_ready);  // Aviso para instalacion electrica
  return NULL;
}

void* exterior_painting(void* data) {
  // Obtener los datos compartidos
  struct shared_data* shared = (struct shared_data*) get_shared_data(data);
  // Espera el aviso de plomeria exterior
  sem_wait(&shared->exterior_plumbing_ready);
  puts("3.1 exterior painting start");
  // La tarea dura una cantidad aleatoria de tiempo
  usleep(lrand48() % shared->max_duration);
  puts("3.1 exterior painting finish");
  // Se avisa que la tarea termino
  sem_post(&shared->exterior_painting_ready);  // Aviso para acabados exteriores
  return NULL;
}

void* interior_plumbing(void* data) {
  // Obtener los datos compartidos
  struct shared_data* shared = (struct shared_data*) get_shared_data(data);
  // Espera el aviso de plomeria exterior
  sem_wait(&shared->exterior_plumbing_ready);
  puts("3.2 interior plumbing start");
  // La tarea dura una cantidad aleatoria de tiempo
  usleep(lrand48() % shared->max_duration);
  puts("3.2 interior plumbing finish");
  // Se avisa que la tarea termino
  sem_post(&shared->interior_plumbing_ready);  // Aviso para pintura interior
  return NULL;
}

void* electrical_installation(void* data) {
  // Obtener los datos compartidos
  struct shared_data* shared = (struct shared_data*) get_shared_data(data);
  // Espera el aviso de techo
  sem_wait(&shared->roof_ready);
  puts("3.3 electrical installation start");
  // La tarea dura una cantidad aleatoria de tiempo
  usleep(lrand48() % shared->max_duration);
  puts("3.3 electrical installation finish");
  // Se avisa que la tarea termino
  sem_post(&shared->electrical_installation_ready);  // Aviso para pintura int..
  return NULL;
}

void* exterior_finishes(void* data) {
  // Obtener los datos compartidos
  struct shared_data* shared = (struct shared_data*) get_shared_data(data);
  // Espera aviso de pintura exterior
  sem_wait(&shared->exterior_painting_ready);
  puts("4.1 exterior finishes start");
  // La tarea dura una cantidad aleatoria de tiempo
  usleep(lrand48() % shared->max_duration);
  puts("4.1 exterior finishes finish");
  // No necesita avisarle a nadie que termino
  return NULL;
}

void* interior_painting(void* data) {
  // Obtener los datos compartidos
  struct shared_data* shared = (struct shared_data*) get_shared_data(data);
  // Espera el aviso de plomeria interior *Y* de instalacion electrica
  sem_wait(&shared->interior_plumbing_ready);
  sem_wait(&shared->electrical_installation_ready);
  puts("4.3 interior painting start");
  // La tarea dura una cantidad aleatoria de tiempo
  usleep(lrand48() % shared->max_duration);
  puts("4.3 interior painting finish");
  // Se avisa que la tarea termino
  sem_post(&shared->interior_painting_ready);  // Aviso para piso
  return NULL;
}

void* floors(void* data) {
  // Obtener los datos compartidos
  struct shared_data* shared = (struct shared_data*) get_shared_data(data);
  // Espera aviso de pintura interior
  sem_wait(&shared->interior_painting_ready);
  puts("5.3 floor start");
  // La tarea dura una cantidad aleatoria de tiempo
  usleep(lrand48() % shared->max_duration);
  puts("5.3 floor finish");
  // Se avisa que la tarea termino
  sem_post(&shared->floor_ready);  // Aviso para acabados interiores
  return NULL;
}

void* interior_finishes(void* data) {
  // Obtener los datos compartidos
  struct shared_data* shared = (struct shared_data*) get_shared_data(data);
  // Espera aviso de piso
  sem_wait(&shared->floor_ready);
  puts("6.3 interior finishes start");
  // La tarea dura una cantidad aleatoria de tiempo
  usleep(lrand48() % shared->max_duration);
  puts("6.3 interior finishes finish");
  // No necesita avisarle a nadie que termino
  return NULL;
}
