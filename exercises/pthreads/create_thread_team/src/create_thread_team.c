// Copyright 2025 Jeisson Hidalgo <jeisson.hidalgo@ucr.ac.cr> CC-BY 4.0
// Ejemplo en clase del profesor Jeisson H.
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>


// Objetivo: hacer este codigo de hacer equipos de hilos reutilizables
// Se utiliza estas subrutinas nuevas con el ejecicio 8
// thread_private_data_t
struct private_data {
  size_t thread_number;  // rank
  size_t thread_count;  // team size *Dato nuevo*
  void* data;  // dirrecion de memoria
  pthread_t thread_id;
};

void* greet(void* data);
// int create_threads(size_t thread_count);
struct private_data* create_threads(const size_t thread_count,
    void* (*routine)(void* data), void* data);
int join_threads(const size_t thread_count, struct private_data* team);

// procedure main(argc, argv[])
int main(int argc, char* argv[]) {
  size_t thread_count = sysconf(_SC_NPROCESSORS_ONLN);
  if (argc == 2) {
    if (sscanf(argv[1], "%zu", &thread_count) != 1) {
      fprintf(stderr, "Error: invalid thread count\n");
      return EXIT_FAILURE;
    }
  }
  // Enviarle los datos compartidos y lo que se quiere que haga
  // Si team regresa la direccion de memoria que se devulve es 0, hubo un error
  struct private_data* team = create_threads(thread_count, greet, NULL);
  if (team) {
    printf("Hello from main thread\n");
    join_threads(thread_count, team);
  } else {
    fprintf(stderr, "Error: could not create thread count\n");
    return EXIT_FAILURE;
  }
  // Es importante que una subrutina puede reportar

  return EXIT_SUCCESS;
}  // end procedure

struct private_data* create_threads(const size_t thread_count,
    void* (*routine)(void* data), void* data) {
  // int error = EXIT_SUCCESS;
  // for thread_number := 0 to thread_count do
  // Ya no se necesita porque lo hace private_data en el struct
  // pthread_t* threads = (pthread_t*) malloc(thread_count * sizeof(pthread_t));

  // la rutina se encarga de inicializar los datos privados
  struct private_data* team = (struct private_data*)
    calloc(thread_count, sizeof(struct private_data));
  if (team) {
    for (size_t thread_number = 0; thread_number < thread_count
        ; ++thread_number) {
      team[thread_number].thread_number = thread_number;
      team[thread_number].thread_count = thread_count;
      team[thread_number].data = data;
      // create_thread(greet, thread_number)
      if (pthread_create(&team[thread_number].thread_id, NULL, routine,
          &team[thread_number]) != EXIT_SUCCESS) {
            // Si falla hay que matar los hilos o esperar a que terminen
            // Matar un hilo es dificil porque puede quedar contaminado
        fprintf(stderr, "Error: could not create secondary thread\n");
        // Espere por los hilos que si se pudieron crear
        join_threads(thread_number, team);
        // Se regresa 0 si al tarea fallo
        return NULL;
      }
    }

  } else {
    fprintf(stderr, "Error: could not allocate %zu threads\n", thread_count);
    return NULL;
  }
  // Se retorna la dirrecion de un arreglo de registros privados de los hilos
  // Caso exitoso: regreso el equipo que se creo, si no sera nulo
  return team;
}

int join_threads(const size_t thread_count, struct private_data* team) {
  // Se recibe el arreglo de registros privados
  // Se asume que no hay error
  int result = EXIT_SUCCESS;
  for (size_t thread_number = 0; thread_number < thread_count
        ; ++thread_number) {
          // NO se pasa la direcion, si no una copia
          // Se espera cada hilo usando el identificador y el arreglo
      const int error = pthread_join(team[thread_number].thread_id, NULL);
      // Reduccion, mucha informacion en solo uno
      // Se toma el primer error que ocurrio
      if (result == EXIT_SUCCESS) {
        result = error;
      }
    }

    free(team);
    return result;
}

// procedure greet:
void* greet(void* data) {
  struct private_data* private_data = (struct private_data*) data;
  printf("Hello from secondary thread %zu of %zu\n"
    , (*private_data).thread_number, private_data->thread_count);
  return NULL;
}  // end procedure
