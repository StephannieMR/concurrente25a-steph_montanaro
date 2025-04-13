// Copyright 2021 Jeisson Hidalgo-Cespedes <jeisson.hidalgo@ucr.ac.cr> CC-BY-4

#ifndef COMMON_H
#define COMMON_H

#include <semaphore.h>
#include <stdlib.h>
#include <unistd.h>

#include "queue.h"

enum {
  ERR_NOMEM_SHARED = EXIT_FAILURE + 1,
  ERR_NOMEM_BUFFER,
  ERR_NO_ARGS,
  ERR_UNIT_COUNT,
  ERR_PRODUCER_COUNT,
  ERR_CONSUMER_COUNT,
  ERR_MIN_PROD_DELAY,
  ERR_MAX_PROD_DELAY,
  ERR_MIN_CONS_DELAY,
  ERR_MAX_CONS_DELAY,
  ERR_CREATE_THREAD,
};

typedef struct simulation {
  size_t unit_count;
  size_t producer_count;
  size_t consumer_count;
  unsigned long producer_min_delay;
  unsigned long producer_max_delay;
  unsigned long consumer_min_delay;
  unsigned long consumer_max_delay;

  // Hacer la cola thread safe para poder usar la cola en disitintos contexto
  // Esto se hace desde el codigode la cola
  queue_t queue;
  // Mutex para proteger next_unit
  pthread_mutex_t can_access_next_unit;
  size_t next_unit;
  sem_t can_consume;
  // Proteger la cuenta de lo que ya ha sido consumido
  pthread_mutex_t can_access_consumed_count;
  size_t consumed_count;
} simulation_t;

unsigned long random_between(unsigned long min, unsigned long max);

void delay_milliseconds(unsigned long milliseconds);
#endif  // COMMON_H
