// Copyright <> <>
// Ejemplo en clase del profesor Jeisson H.

#define _POSIX_C_SOURCE 199506L
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// Se crean constantes para definir la cantidad de quipos y de tiros
#define team_count 2
#define shot_count 3

// Se crea un registro de memoria para guardar los datos privados de cada equipo
typedef struct {
  size_t team_number;  // Equipo al que pertenece
  size_t athlete_number;  // Quien es
  double** best_shots;  // Donde tengo que escribir, datos compartidos
} athlete_data_t;

/**
 * @brief Realiza la competencia de lanzamiento de bala
 * @param athlete_count Cantidad de miembros en cada equipo
 * @param best_shots Matriz para almacenar los mejores lanzamientos (Opcion 3)
 */
void compete(const size_t athlete_count, double** best_shots);

/**
 * @brief Crea la pizarra (matriz) donde se gurdan los mejores resultados
 * @param rows Cantidad de filas
 * @param cols Cantidad de columnas
 * @return Puntero a la matriz creada o NULL si hay error
 */
double** create_double_matrix(const size_t rows, const size_t cols);

/**
 * @brief Borra la pizarra al terminar
 * @param matrix Matriz a liberar
 * @param rows Cantidad de filas
 */
void destroy_double_matrix(double** matrix, size_t rows);

/**
 * @brief Simula los tres lanzamientos de cada atleta del equipo
 * @param data Puntero al private_data del atleta.
 * @return NULL, porque se escribe en la pizarra.
 */
void* athlete(void* data);

/**
 * @brief Simula un lanzamiento de bala
 * @param team_number Numero del equipo
 * @param athlete_number Numero del atleta dentro del equipo.
 * @return Distancia del mejor lanzamiento del atleta
 */
double shot(const size_t team_number, const size_t athlete_number);

/**
 * @brief Genera un numero aleatorio para simular la distancia del lanzamiento
 * @param min Distancia minima (0 metros)
 * @param max Distancia maxima (25 metros)
 * @return Numero resultante
 */
double random_f(const double min, const double max);

/**
 * @brief Muestra los resultados.
 * @param athlete_count Cantidad de miembros por equipo
 * @param best_shots Matriz con los mejores lanzamientos
 */
void print_result(const size_t athlete_count, double** best_shots);

// + procedure main:
// Arbitro
int main(int argc, char* argv[]) {
  // Error si no se dice la cantidad de miembros en la linea de comandos
  if (argc < 2) {
      fprintf(stderr, "Usage: %s athlete_count\n", argv[0]);
      return 1;
  }

  // Error si no se ingrea un argumento valido
  size_t athlete_count = 0;
  if (sscanf(argv[1], "%zu", &athlete_count) != 1) {
      fprintf(stderr, "error: invalid athlete count\n");
      return 1;
  }

  // Error si el numero de miembros no es impar
  if (athlete_count % 2 == 0) {
      fprintf(stderr, "error: athlete count must be odd\n");
      return 1;
  }

  // Si de argumento es un numero impar, se crea la pizarra
  double** best_shots = create_double_matrix(team_count, athlete_count);
  // Error si no se pudo crear la pizarra
  if (!best_shots) {
      fprintf(stderr, "Error: not enough memory\n");
      return 1;
  }

  // Si la pizarra se creo correctamente, comienza la simulacion
  // Semilla para los numeros aleatorios
  srand(time(NULL) + clock());
  // Empieza la competencia
  compete(athlete_count, best_shots);
  // Se muestran los resultados finales
  print_result(athlete_count, best_shots);
  // Se borra la pizarra
  destroy_double_matrix(best_shots, team_count);

  return 0;
}

void compete(const size_t athlete_count, double** best_shots) {
  // Se reserva espacio para los hilos de cada equipo (arreglo de punteros)
  pthread_t** threads = calloc(team_count, sizeof(pthread_t*));
  // Assert es para verificar condiciones en tiempo de ejecucion
  // Se quiere verificar si los calloc funcionaron y evitar segmentation fault
  assert(threads);
  // Se reserva memoria para la informacion de los miembros de cada equipo
  // (arreglo de punteros)
  athlete_data_t** athlete_data = calloc(team_count, sizeof(athlete_data_t*));
  assert(athlete_data);

  // Por cada equipo
  for (size_t team_number = 0; team_number < team_count; ++team_number) {
    // Se reserva memoria para los hilos (atletas) del equipo
    threads[team_number] = calloc(athlete_count, sizeof(pthread_t));
    assert(threads[team_number]);
    // Se reserva memoria para la informacion de cada hilo (atleta)
    athlete_data[team_number] = calloc(athlete_count, sizeof(athlete_data_t));
    assert(athlete_data[team_number]);

    // Para cada atleta
    for (size_t athlete_number = 0; athlete_number < athlete_count;
        ++athlete_number) {
      // Se asigna a que equipo pertenece
      athlete_data[team_number][athlete_number].team_number = team_number;
      // Cual es su numero dentro del equipo
      athlete_data[team_number][athlete_number].athlete_number = athlete_number;
      // Donde se registran sus mejores lanzamientos
      athlete_data[team_number][athlete_number].best_shots = best_shots;

      // Se crea el hilo  dle atleta
      pthread_create(&threads[team_number][athlete_number], NULL, athlete,
          &athlete_data[team_number][athlete_number]);
      /**
       * Explicacon de los argumentos de pthread_create:
       * 1. Es la dirección de memoria donde se almacenará el identificador del
       *    hilo, es arreglo de punteros  para los hilos de cada equipo
       * 2. Estos hilos usan los valores predeterminados, por eso NULL
       * 3. Es la accion que cada hilo tiene que hacer
       * 4. Es un puntero a la informacion privada del atleta en cuestion
       */
    }
  }

  // Para cada equipo
  for (size_t team_number = 0; team_number < team_count; ++team_number) {
    // y cada atleta
    for (size_t athlete_number = 0; athlete_number < athlete_count;
        ++athlete_number) {
      // Se espera que cada atleta termine de participar
      pthread_join(threads[team_number][athlete_number], NULL);
    }
    // Se libera la memoria en el orden inverso al que fue creada
    free(athlete_data[team_number]);
    free(threads[team_number]);
  }
  free(athlete_data);
  free(threads);
}

void* athlete(void* data) {
  // Cast de la referencia generica al la informacion del atleta
  athlete_data_t* athlete_data = (athlete_data_t*)data;
  // Se averigua a que numero pertence
  const size_t team_number = athlete_data->team_number;
  // Se averigua que numero es dentro de su equipo
  const size_t athlete_number = athlete_data->athlete_number;
  // Se llama a shot para calcular el mejor tiro y guardarlo en la pizarra
  athlete_data->best_shots[team_number][athlete_number] =
      shot(team_number, athlete_number);
  return NULL;
}


double shot(const size_t team_number, const size_t athlete_number) {
  // Cada participante tiene 3 oportunidades
  double my_best_shot = 0.0;
  for (size_t shot_number = 0; shot_number < shot_count; ++shot_number) {
    // Se simula el disparo con la generacion de un numero aletorio
    double shot_distance = random_f(0.0, 25.0);
    // Si la distancia del tira actual es mejor que la anterio se actualiza
    if (shot_distance > my_best_shot) {
      my_best_shot = shot_distance;
    }
  }
  // Se muestra cual fue el mejor tiro de los 3 que hizo el atleta
  printf("%zu.%zu: best shot put %.3lfm\n", team_number + 1, athlete_number + 1,
      my_best_shot);
  return my_best_shot;
}

double random_f(const double min, const double max) {
  // Se genera un numero aletorio entre 0 y 25 metros
  return min + (double) rand() / RAND_MAX * (max - min);
}

void print_result(const size_t athlete_count, double** best_shots) {
  // Se cuentan los puntos por cada equipo
  assert(team_count == 2);
  size_t team_scores[team_count] = { 0 };
  // Para cada atleta
  for (size_t athlete_number = 0; athlete_number < athlete_count;
      ++athlete_number) {
    // Se le da un punto al ganador de cada ronda
    if (best_shots[0][athlete_number] > best_shots[1][athlete_number]) {
      ++team_scores[0];  // Punto para el equipo 1
    } else if (best_shots[1][athlete_number] > best_shots[0][athlete_number]) {
      ++team_scores[1];  // Punto para el equipo 2
    } else {
      printf("draw for round %zu\n", athlete_number);  // Si hubo un empate
    }
  }

  // Imprimir el resultado de cual equipo fue el ganador
  const size_t winner = team_scores[0] > team_scores[1] ? 1 :
      team_scores[1] > team_scores[0] ? 2 : 0;
  printf("result %zu:%zu, team %zu wins\n", team_scores[0], team_scores[1],
      winner);
}

double** create_double_matrix(const size_t rows, const size_t cols) {
  double** matrix = calloc(rows, sizeof(double*));
  if (matrix) {
    for (size_t row = 0; row < rows; ++row) {
      if ((matrix[row] = calloc(cols, sizeof(double))) == NULL) {
        destroy_double_matrix(matrix, rows);
        return NULL;
      }
    }
  }
  return matrix;
}

void destroy_double_matrix(double** matrix, size_t rows) {
  if (matrix) {
    for (size_t row = 0; row < rows; ++row) {
      free(matrix[row]);
    }
    free(matrix);
  }
}
