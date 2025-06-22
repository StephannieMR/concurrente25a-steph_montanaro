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

public:
  // Mapea tipos de datos C++ a tipos de datos MPI
  // MPI solo entiende tipos de datos primitivos, esto es una forma facil de
  // traducir los tipos de datos C++ a tipos de datos MPI
  static inline MPI_Datatype map(bool) { return MPI_C_BOOL; }
  static inline MPI_Datatype map(char) { return MPI_CHAR; }
  static inline MPI_Datatype map(unsigned char) { return MPI_UNSIGNED_CHAR; }
  static inline MPI_Datatype map(short) { return MPI_SHORT; }
  static inline MPI_Datatype map(unsigned short) { return MPI_UNSIGNED_SHORT; }
  static inline MPI_Datatype map(int) { return MPI_INT; }
  static inline MPI_Datatype map(unsigned) { return MPI_UNSIGNED; }
  static inline MPI_Datatype map(long) { return MPI_LONG; }
  static inline MPI_Datatype map(unsigned long) { return MPI_UNSIGNED_LONG; }
  static inline MPI_Datatype map(long long) { return MPI_LONG_LONG; }
  static inline MPI_Datatype map(unsigned long long) { return MPI_UNSIGNED_LONG_LONG; }
  static inline MPI_Datatype map(float) { return MPI_FLOAT; }
  static inline MPI_Datatype map(double) { return MPI_DOUBLE; }
  static inline MPI_Datatype map(long double) { return MPI_LONG_DOUBLE; }

 public:
 // Plantilla para enviar cualquier tipo de dato primitivo a otro proceso
  template <typename DataType>
  void send(const DataType& value, const int toProcess, const int tag = 0) {
    if (MPI_Send(&value, /*count*/ 1, Mpi::map(value), toProcess,
        tag, MPI_COMM_WORLD) != MPI_SUCCESS) {
      throw Error("could not send value", *this);
    }
  }
  // Plantilla para recibir cualquier tipo de dato primitivo de otro proceso
  template <typename DataType>
  void receive(DataType& value, const int fromProcess,
      const int tag = MPI_ANY_TAG) {
    if (MPI_Recv(&value, /*count*/ 1, Mpi::map(value), fromProcess, tag,
        MPI_COMM_WORLD, MPI_STATUS_IGNORE) != MPI_SUCCESS) {
      throw Mpi::Error("could not receive value", *this);
    }
  }
};
