// Copyright 2024 ECCI-UCR CC-BY 4.0
#pragma once

#include <algorithm>
#include <limits>
#include <cmath>
#include <vector>

// Utiliza el mergesort antes resuelto para calcular la mediana
#include "mergesort.hpp"
// Obtener el minimo
template <typename Type>
Type minimum(const std::vector<Type>& values) {
  // Inicializa el minimo con el valor mas grande
  Type result = std::numeric_limits<Type>::max();
  // Paraleliza el for. Cada hilo trabaja con una parte del vector.
  // 'reduction(min:result)' hace que cada hilo calcule su minimo
  // y luego se combinan todos para encontrar el menor de todos
  #pragma omp parallel for default(none) shared(values) reduction(min:result)
  for (size_t index = 0; index < values.size(); ++index) {
    if (values[index] < result) {
      result = values[index];
    }
  }
  return result;
}

// Obtener el maximo
template <typename Type>
Type maximum(const std::vector<Type>& values) {
  // Inicializa el maximo con el valor mas pequeño
  Type result = std::numeric_limits<Type>::min();
  // Lo mismo que en el minimo
  #pragma omp parallel for default(none) shared(values) reduction(max:result)
  for (size_t index = 0; index < values.size(); ++index) {
    if (values[index] > result) {
      result = values[index];
    }
  }
  return result;
}

// template <typename Type>
// Type sum(const std::vector<Type>& values) {
//   Type result = Type();
//   #pragma omp parallel default(none) shared(values, result)
//   {
//     Type my_partial_sum = {};  // Suma parcial de cada hilo
//     #pragma omp for
//     for (size_t index = 0; index < values.size(); ++index) {
//       my_partial_sum += values[index];
//     }
//     // Sección crítica para acumular las sumas parciales
//     // #pragma omp critical(can_access_result)
//     #pragma omp atomic
//     result += my_partial_sum;
//   }
//   return result;
// }

// Obtener la suma
template <typename Type>
Type sum(const std::vector<Type>& values) {
  Type result = Type();
  // 'reduction(+:result)' hace que cada hilo acumule su suma
  // y luego se combinen automáticamente
  #pragma omp parallel for default(none) shared(values) reduction(+:result)
  for (size_t index = 0; index < values.size(); ++index) {
    result += values[index];
  }
  return result;
}

// Obtener la media/promedio
template <typename Type>
double average(const std::vector<Type>& values) {
  return values.size() > 0 ? double(sum(values)) / values.size() : 0.0; // NOLINT
}

// Calcular el cuadrado de una valor
template <typename Type>
inline Type square(const Type& value) {
  return value * value;
}

// Obtener la desviacion estandar
template <typename Type>
double std_dev(const std::vector<Type>& values) {
  if (values.size() >= 2) {
    const double avg = average(values);  // Calcula el promedio
    double square_sum = 0.0;
    // Cada hilo calcula su suma de (valor - promedio)^2
    #pragma omp parallel for reduction(+:square_sum) \
      default(none) shared(values, avg)
    for (size_t index = 0; index < values.size(); ++index) {
      square_sum += square(values[index] - avg);
    }
    // Formula de desviacion estandar
    return std::sqrt(square_sum / (values.size() - 1));
  }
  return 0.0;
}

// Calcular la mediana
template <typename Type>
double median(std::vector<Type>& values) {
  const size_t count = values.size();
  if (count > 0) {
    // std::sort(values.begin(), values.end());
    // Ordena el vector con mergesort antes resuelto
    mergesort(values);
    // Si la cantidad es impar, devuelve el del medio
    if (count % 2) {
      return values[count / 2];
    } else {
       // Si es par, devuelve el promedio de los dos del medio
      return (values[count / 2] + values[count / 2 - 1]) / 2.0;
    }
  }
  return 0.0;
}
