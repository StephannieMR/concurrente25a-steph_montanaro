// Copyright 2021 Jeisson Hidalgo-Cespedes <jeisson.hidalgo@ucr.ac.cr> CC-BY-4

#include <assert.h>
#include <stdlib.h>

#include "queue.h"

void queue_remove_first_unsafe(queue_t* queue);
bool queue_is_empty_unsafe(queue_t* queue);

int queue_init(queue_t* queue) {
  // Init ausme que la cola no esta vacia
  assert(queue);
  // Crear el mutex
  int error = pthread_mutex_init(&queue->can_access_queue, /*attr*/ NULL);
  // No se puede bloquear el mutex antes de inicializarlo
  queue->head = NULL;
  queue->tail = NULL;
  return error;
}

int queue_destroy(queue_t* queue) {
  queue_clear(queue);
  // Destruir el mutex
  return pthread_mutex_destroy(&queue->can_access_queue);
}

bool queue_is_empty(queue_t* queue) {
  assert(queue);
  // Podria haber una condicion de carrera si alguien esta haciendo dequeue y
  // queue_is_empty
  pthread_mutex_lock(&queue->can_access_queue);
  bool result = queue->head == NULL;
  pthread_mutex_unlock(&queue->can_access_queue);
  return result;
}

// El nombre insita a que haya un mutex para poderlo usar
bool queue_is_empty_unsafe(queue_t* queue) {
  assert(queue);
  return queue->head == NULL;
}

int queue_enqueue(queue_t* queue, const size_t data) {
  assert(queue);
  int error = EXIT_SUCCESS;

  // Crear un nodo en memoria dinamica, no genera condicion de carrera porque no
  // se esta modificando memoria publica
  queue_node_t* new_node = (queue_node_t*) calloc(1, sizeof(queue_node_t));
  if (new_node) {
    new_node->data = data;

    // Cuando se accede a la cola es cuando puede haber condicion de carrera
    // Intercambio de punteros
    pthread_mutex_lock(&queue->can_access_queue);
    if (queue->tail) {
      queue->tail = queue->tail->next = new_node;
    } else {
      queue->head = queue->tail = new_node;
    }
    pthread_mutex_unlock(&queue->can_access_queue);
  } else {
    error = EXIT_FAILURE;
  }

  return error;
}

int queue_dequeue(queue_t* queue, size_t* data) {
  assert(queue);
  int error = 0;


  pthread_mutex_lock(&queue->can_access_queue);
  // Es necesario tener un mutex porque unhilo puede ir preguntando,
  // mientras otro quita el ultimo elemento y entonces cuando el hilo quiere
  // usar la cola, se da un segmentatuion fault porque la cola esta vacia pero
  // no le avisaron, por eso el mutex debe de rodear todo (exclusion mutua)
  // ---
  // Si se usara el solo el if_empty se genera un bello durmiento, el mismo hilo
  // esta tratando del entrar al puente angosto mientras eya esta ahi.
  // COMO ESTOY EN EL PUENTE ANGOSTO PUEDO LLAMAR RUTNIAS INSEGURAS
  if (!queue_is_empty_unsafe(queue)) {
    if (data) {
      // En esta version de la cola siempre se quita la cabeza al descolar
      *data = queue->head->data;
    }
    queue_remove_first_unsafe(queue);
  } else {
    error = EXIT_FAILURE;
  }
  pthread_mutex_unlock(&queue->can_access_queue);

  return error;
}

// Diseno por contrato, esta subrutina supone que la cola no esta vacia
// Si se usa un mutex podria pasar lo de dequeue, asi que no es un buen
// candidato para ser protegido
void queue_remove_first_unsafe(queue_t* queue) {
  assert(queue);
  // Los assert solo gneneran codigo en la version debug, por eso con la version
  // release si funciona y en la otra se queda pegado, por lo que no se puede
  // se corrige llamando a la version unfase
  // Lo que pasa es que este codgio se llama dentro de un puente angosto
  // (dequeue), esta llamndo un metodo threadsafe dentro de uno unsafe
  assert(!queue_is_empty_unsafe(queue));
  queue_node_t* node = queue->head;
  queue->head = queue->head->next;
  free(node);
  if (queue->head == NULL) {
    queue->tail = NULL;
  }
}

void queue_clear(queue_t* queue) {
  assert(queue);
  // Se mete todo en una region critica que usa rutinas unsafe
  pthread_mutex_lock(&queue->can_access_queue);
  while (!queue_is_empty_unsafe(queue)) {
    queue_remove_first_unsafe(queue);
  }
  pthread_mutex_unlock(&queue->can_access_queue);
}
