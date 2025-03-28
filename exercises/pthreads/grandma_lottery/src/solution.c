// Copyright <year> <You>
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>

void* buy_lottery(void* data);
size_t random_number();

int main(void) {
  // Crear los 2 nietos
  pthread_t grandson1, grandson2;

  int error1 = pthread_create(&grandson1, NULL, buy_lottery, NULL);
  int error2 = pthread_create(&grandson2, NULL, buy_lottery, NULL);
  // Manejo de errores
  if (error1 || error2) {
    fprintf(stderr, "ERROR: could not create second thread");
    return error1;
  }

  void* number1 = NULL;
  void* number2 = NULL;
  pthread_join(grandson1, &number1);
  pthread_join(grandson2, &number2);

  // printf("%d %d\n", *(int*)number1, *(int*)number2);
  printf("Number 1:%zu \nNumber 2:%zu\n", (size_t)number1, (size_t)number2);

  // free(number1);
  // free(number2);

  return EXIT_SUCCESS;
}

void* buy_lottery(void* data) {
  (void) data;
  // Option 1:
  // size_t* number = (size_t*) malloc (sizeof(size_t));
  // * number = random_number();

  // Option 2:
  size_t number = random_number();
  return (void*)number;
}

size_t random_number() {
  unsigned my_seed = time(NULL) + clock();
  size_t number = rand_r(&my_seed) % 100;
  return number;
}
