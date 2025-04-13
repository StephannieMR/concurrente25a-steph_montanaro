// Copyright 2021 Jeisson Hidalgo-Cespedes <jeisson.hidalgo@ucr.ac.cr> CC-BY-4

#include <stdio.h>
#include <unistd.h>


#include "common.h"
#include "producer.h"

// Se implementa la version 1 del pseudocodigo
void* produce(void* data) {
  // const private_data_t* private_data = (private_data_t*)data;
  simulation_t* simulation = (simulation_t*)data;

  while (true) {
    // declare my_unit := 0
    size_t my_unit = 0;
    // Entramos al puente angosto
    // lock(can_access_next_unit)
    // Yo soy porductor necesito acceder a la siguiente unidad para sacar
    // una copia
    pthread_mutex_lock(&simulation->can_access_next_unit);
    // If is there pending work, take a unit for producing
    // next_unit necesita ser protegido par aque 2 hilso del mismo equipo no lo
    // cambien al mismo tiempo
    if (simulation->next_unit < simulation->unit_count) {
      // Debe de estas antes del mutex, porque es variable local
      my_unit = ++simulation->next_unit;
    } else {
      // unlock(can_access_next_unit)
      pthread_mutex_unlock(&simulation->can_access_next_unit);
      // break while
      break;
    }
    // Limpieza despues de la salida abrupta
    // unlock(can_access_next_unit)
    pthread_mutex_unlock(&simulation->can_access_next_unit);

    /* usleep(1000 * random_between(simulation->producer_min_delay,
      simulation->producer_max_delay)); */
    delay_milliseconds(random_between(simulation->producer_min_delay,
      simulation->producer_max_delay));
    queue_enqueue(&simulation->queue, my_unit);
    printf("Produced %zu\n", my_unit);

    // signal(can_consume)
    // Senal de semaforo
    sem_post(&simulation->can_consume);
  }

  return NULL;
}
