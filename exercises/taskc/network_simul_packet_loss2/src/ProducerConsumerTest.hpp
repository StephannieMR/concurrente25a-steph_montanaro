// Copyright 2020-2024 Jeisson Hidalgo-Cespedes. ECCI-UCR. CC BY 4.0

#ifndef PRODUCERCONSUMERTEST_HPP
#define PRODUCERCONSUMERTEST_HPP

#include <cstddef>
#include <vector>

#include "common.hpp"

// Forward declarations
class AssemblerTest;
class ConsumerTest;
class DispatcherTest;
class ProducerTest;

/**
 * @brief Controller class that simulates the message passing between
 * producer and consumers through a dispatcher.
 */
// Esta clase se encarga de la simulacion, se tiene mucha *abstraccion* pues se
// asume que las demas clases involucradas funcionan correctamente y solo hace
// falta usarlas para solucionar el problema (ProducerConsumerTest.cpp)
class ProducerConsumerTest {
  DISABLE_COPY(ProducerConsumerTest);

 private:
  // Los datos que se reciben de la linea de argumentos (uno mas que antes)
  /// Number of packages to be produced
  size_t packageCount = 0;
  /// Number of consumer threads
  size_t consumerCount = 0;
  /// Delay of producer to create a package, negative for max random
  int productorDelay = 0;
  /// Delay of dispatcher to dispatch a package, negative for max random
  int dispatcherDelay = 0;
  /// Delay of consumer to consume a package, negative for max random
  int consumerDelay = 0;
  /// Probability of assembler to lose packages
  double packageLossProbability = 0.0;

 private:
  // Estas clases heredan de las clases abstractas de prodcons
  // Es mejor hacerlo en memoria dinamica porque todos son hilos
  /// Producer of the simulated network messages
  ProducerTest* producer = nullptr;
  /// A dispatcher of the of the simulated network messages
  DispatcherTest* dispatcher = nullptr;
  // Vector de puteros para la cantidad de consumidores que entra como args
  /// Consumers of the simulated network messages
  std::vector<ConsumerTest*> consumers;
  // Declarar el assembler
  /// Assembler that can lose network packages
  AssemblerTest* assembler = nullptr;

 public:
  /// Constructor
  ProducerConsumerTest() = default;
  /// Destructor
  ~ProducerConsumerTest();
  /// Start the simulation
  int start(int argc, char* argv[]);

 private:
  /// Analyze the command line arguments
  int analyzeArguments(int argc, char* argv[]);
  /// Create network threads: producers, consumers, assemblers and dispatchers
  void createThreads();
  /// Intercommunicate threads using queues
  void connectQueues();
  /// Start the execution of threads
  void startThreads();
  /// Wait (join) the secondary threads
  void joinThreads();
};

#endif  // PRODUCERCONSUMERTEST_HPP
