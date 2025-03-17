// Copyright 2021 Jeisson Hidalgo <jeisson.hidalgo@ucr.ac.cr> CC-BY 4.0

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
// #include <unistd.h>

/**
 * @brief Procedimiento que dependiendo del número recibido saluda o se despide.
 * 
 * @param data Número que determina el comportamiento.
 * @return Siempre retorna NULL;
 */
void* greet(void* data);

// + procedure main:
int main(void) {
  // + create_thread(greet)
  size_t number = 2;  // Variable inicializada en 2

  // Creación del primer hilo
  pthread_t thread;
  // En lugar de enviar nulo, se envia como referencia la variable
  int error = pthread_create(&thread, /*attr*/ NULL, greet, /*arg*/ &number);

  // Se toman decisiones dependiendo si de la creación del hilo secundario
  if (error == EXIT_SUCCESS) {
    // print "Hello from main thread"
    printf("Hello from main thread\n");
    pthread_join(thread, /*value_ptr*/ NULL);
  } else {
    // Si fallo se muestra el error estándar
    fprintf(stderr, "Error: could not create secondary thread\n");
  }
  return error;
}  // + end procedure

// + procedure greet:
// El pthread_create solo permite un puntero generico
void* greet(void* data) {
  // Se debe crear un cast para usar la variable size_t
  size_t number = *(size_t*)data;

  // Si number es 0, el hilo se despide
  if (number == 0) {
    printf("Goodbye from %zu thread\n", number);
  } else {
    // Si el numero es mayor que 0
    // Primero se imprime el saludo del hilo
    printf("Hello from %zu thread\n", number);

    // Decrementar el número
    size_t newNumber = number - 1;

    // Crear un nuevo hilo
    pthread_t newThread;

    // Reservar memoria dinamica para el número del hilo
    size_t* newNumberPtr = (size_t*)malloc(sizeof(size_t));
    // Manejar excepción
    if (newNumberPtr == NULL) {
      fprintf(stderr, "Error: could not reserve memory\n");
      return NULL;
    }
    *newNumberPtr = newNumber;

    // Creciación del hilo
    int error = pthread_create(&newThread, NULL, greet, newNumberPtr);
    // Manejo de excepción si no se puede crear más hilos
    if (error != EXIT_SUCCESS) {
      fprintf(stderr, "Error: could not create a new thread\n");
      free(newNumberPtr);  // Liberar la memoria en caso de error
      return NULL;
    }

    pthread_join(newThread, NULL);

    free(newNumberPtr);
  }
    return NULL;
}  // + end procedure
