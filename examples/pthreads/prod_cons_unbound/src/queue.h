// Copyright 2021 Jeisson Hidalgo-Cespedes <jeisson.hidalgo@ucr.ac.cr> CC-BY-4
// TODO(all): Implement a thread-safe queue

#ifndef QUEUE_H
#define QUEUE_H

#include <pthread.h>
#include <stdbool.h>

// La cola es publica y de enteros
typedef struct queue_node {
  size_t data;
  struct queue_node* next;
} queue_node_t;

typedef struct {
  // Mutex para hacer la cola threadsafe
  pthread_mutex_t can_access_queue;
  queue_node_t* head;
  queue_node_t* tail;
} queue_t;

/**
 * @todo: document all interfaces
 * @remarks This subroutine is NOT thread-safe
 */
// Normalmente los destructuctores y constructores no pueden ser threadsafe,
// porque son los que inicializan los formas de control de concurrencia
// Documentar que no se pueden invocar en un ambiente concurrente
int queue_init(queue_t* queue);
int queue_destroy(queue_t* queue);

/**
 * @remarks This subroutine is thread-safe
 */
bool queue_is_empty(queue_t* queue);
int queue_enqueue(queue_t* queue, const size_t data);
int queue_dequeue(queue_t* queue, size_t* data);
void queue_clear(queue_t* queue);

#endif  // QUEUE_H
