// Copyright 2023 Jeisson Hidalgo jeisson.hidalgo@ucr.ac.cr CC-BY-4
#include <omp.h>
#include <algorithm>
#include <vector>

// Ordena el vector usando el algoritmos merge sort
template <typename Type>
void mergesort(std::vector<Type>& values, const ptrdiff_t left,
    const ptrdiff_t right) {
  // Count of elements we have to sort
  const ptrdiff_t count = right - left;
  // Si o hay tantos elementos
  if (count > 1024) {
    if (count > 0) {
      // Calcula el punto medio para dividir el vector en dos mitades
      const size_t mid = (left + right) / 2;
      // #pragma omp taskgroup
      // {
      // Sort left half of the array
      // Esta tarea puede ser ejecutada por otro hilo
      // untied: permite que la tarea cambie de hilo si se suspende
      // default(none): obliga a especificar qué variables se usan
      // shared(values): el vector es compartido entre los hilos
      // firstprivate(left, mid): se hace una copia privada de left y mid
      #pragma omp task untied if (count >= 5000) \
        default(none) shared(values) firstprivate(left, mid)
      mergesort(values, left, mid);
      // Creamos otra tarea para ordenar la mitad derecha
      // Sort right half of the array
      #pragma omp task untied if (count >= 5000) \
        default(none) shared(values) firstprivate(mid, right)
      mergesort(values, mid + 1, right);
      // Both halves are sorted, merge them into a temp vector
      // Esperamos a que ambas tareas terminen antes de continuar
      #pragma omp taskwait  // nowait
      // Una vez que ambas mitades están ordenadas, las unimos
      std::vector<Type> temp;
      temp.reserve(count + 1);  // Reservar espacio
      // Combinar
      std::merge(values.begin() + left, values.begin() + mid + 1,
          values.begin() + mid + 1, values.begin() + right + 1,
          std::back_inserter(temp));
      // Copy the sorted temp vector back to the original vector
      std::copy(temp.begin(), temp.end(), values.begin() + left);
    }
  } else {
    // Si hay pocos elementos, usamos sort secuencial (más rápido)
    std::sort(values.begin() + left, values.begin() + right + 1);
  }
}

// Region paralela del programa
template <typename Type>
void mergesort(std::vector<Type>& values,
      const int thread_count = omp_get_max_threads()) {
  // Crear una region paralela con la cantidad de hilos
  #pragma omp parallel num_threads(thread_count) default(none) shared(values)
  // Solo un hilo ejecuta la llamada incial
  // Los demas hilos quedan para ejecutara las demas tareas
  #pragma omp single
  mergesort(values, 0, values.size() - 1);
}
