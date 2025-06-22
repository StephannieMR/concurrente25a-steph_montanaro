// Copyright 2024 ECCI-UCR CC-BY-4
#pragma once

#include <mpi.h>
#include <stdexcept>
#include <string>

class Mpi {
  // Deshabilitar las operaciones de copia y movimiento poruqe MPI se inicializa
  // y termina en un solo proceso
  Mpi(const Mpi& other) = delete;
  Mpi(Mpi&& other) = delete;
  Mpi& operator=(const Mpi& other) = delete;
  Mpi& operator=(Mpi&& other) = delete;

  // Varables privadas
 private:
  int processNumber = -1;
  int processCount = -1;
  std::string hostname;

  // Constrctor
 public:
 // Clase de error personalizada para manejar errores de MPI
  class Error : public std::runtime_error {
   public:
   // Constructor de Error que recibe un mensaje y lo pasa a la clase base
    explicit Error(const std::string& message)
      : std::runtime_error(message) {
    }
    // Constructor de Error que recibe un mensaje y el objeto Mpi para agregar
    Error(const std::string& message, const Mpi& mpi)
      : Error(mpi.getHostname() + ':' + std::to_string(mpi.rank())
        + ": " + message) {
    }
    // Constructor de Error que recibe un mensaje, el objeto Mpi y el número de
    // hilo para agregar información adicional al mensaje
    Error(const std::string& message, const Mpi& mpi, const int threadNumber)
      : Error(mpi.getHostname() + ':' + std::to_string(mpi.rank())
        + '.' + std::to_string(threadNumber) + ": " + message) {
    }
  };

 // Inicializa MPI y obtiene el número de proceso, el número total de procesos y
 // el nombre del host
  Mpi(int& argc, char**& argv) {
    // Inicializa MPI
    if (MPI_Init(&argc, &argv) != MPI_SUCCESS) {
      // Todos los errores de MPI se manejan con Error
      throw Error("could not init MPI");
    }
    // Obtiene el numero del proceso
    if (MPI_Comm_rank(MPI_COMM_WORLD, &this->processNumber) != MPI_SUCCESS) {
      throw Error("could not get MPI rank");
    }
    // Obtiene el numero total de procesos
    if (MPI_Comm_size(MPI_COMM_WORLD, &this->processCount) != MPI_SUCCESS) {
      throw Error("could not get MPI size");
    }
    // Obtiene el nombre del host
    char processHostname[MPI_MAX_PROCESSOR_NAME] = { '\0' };
    int hostnameLen = -1;
    if (MPI_Get_processor_name(processHostname, &hostnameLen) != MPI_SUCCESS) {
      throw Error("could not get processor name");
    }
    this->hostname = processHostname;
  }
  // Destructor, destruye el objeto MPI
  ~Mpi() {
    MPI_Finalize();
  }

 public:
 // Getters
  inline int getProcessNumber() const {
    return processNumber;
  }
  inline int getProcessCount() const {
    return processCount;
  }
  inline std::string getHostname() const {
    return hostname;
  }
  inline int rank() const {
    return this->getProcessNumber();
  }
  inline int size() const {
    return this->getProcessCount();
  }
};
