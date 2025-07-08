// Copyright 2020-2024 Jeisson Hidalgo-Cespedes. ECCI-UCR. CC BY 4.0

#include <cstdlib>
#include <iostream>

#include "ProducerConsumerTest.hpp"
#include "AssemblerTest.hpp"
#include "ConsumerTest.hpp"
#include "DispatcherTest.hpp"
#include "ProducerTest.hpp"

const char* const usage =
  "Usage: netsim packages consumers prod_delay disp_delay cons_delay\n"
  "\n"
  "  packages    number of packages to be produced\n"
  "  consumers   number of consumer threads\n"
  "  prod_delay  delay of producer to create a package\n"
  "  disp_delay  delay of dispatcher to dispatch a package\n"
  "  cons_delay  delay of consumer to consume a package\n"
  "  loss_prob   probability to loss packages [0, 100]\n"
  "\n"
  "Delays are in milliseconds, negatives are maximums for random delays\n";

ProducerConsumerTest::~ProducerConsumerTest() {
  // Ahora se necesita un ciclo extra para borrar cada productor
  for (ProducerTest* producer : this->producers) {
    delete producer;
  }
  delete this->assembler;
  delete this->dispatcher;
  for (ConsumerTest* consumer : this->consumers) {
    delete consumer;
  }
}

// Se encarga de montar la maquinaria concurrente (diagrama)
int ProducerConsumerTest::start(int argc, char* argv[]) {
  // Parse arguments and store values in this object's attributes
  if (int error = this->analyzeArguments(argc, argv)) {
    return error;
  }
  // Create objects for the simulation
  this->createThreads();
  // Communicate simulation objects
  this->connectQueues();
  // Start the simulation
  this->startThreads();
  // Wait for objects to finish the simulation
  this->joinThreads();
  // Simulation finished
  return EXIT_SUCCESS;
}

int ProducerConsumerTest::analyzeArguments(int argc, char* argv[]) {
  // 7 + 1 arguments are mandatory
  // Si se reciben menos de 8 argumentos, error
  // Si son 8, se toma como que la cola no es acotada
  if (argc < 8) {
    std::cout << usage;
    return EXIT_FAILURE;
  }
  int index = 1;
  this->packageCount = std::strtoull(argv[index++], nullptr, 10);
  this->remainingPackageToProduce = this->packageCount;
  // Se necesita contar los productores tambien
  this->producerCount = std::strtoull(argv[index++], nullptr, 10);
  this->consumerCount = std::strtoull(argv[index++], nullptr, 10);
  this->productorDelay = std::atoi(argv[index++]);
  this->dispatcherDelay = std::atoi(argv[index++]);
  this->consumerDelay = std::atoi(argv[index++]);
  this->packageLossProbability = std::atof(argv[index++]);
  // Si son 9, se toma la capacidad maxima de la cola
  if (argc >= 9) {
    this->queueCapacity = std::strtoul(argv[index++], nullptr, 10);
  }
  // TODO(any): Validate that given arguments are fine
  return EXIT_SUCCESS;
}

void ProducerConsumerTest::createThreads() {
  // Ahora en necesario crear varios ProducerTest
  // Crear los objetos para la simualcion
  this->producers.resize(this->producerCount);
  // Se recorre cada uno para inicializar sus campos
  for (size_t index = 0; index < this->producerCount; ++index) {
    this->producers[index] = new ProducerTest(this->packageCount
      , this->productorDelay
      , this->consumerCount
      , index
      , this->producerCount
      , this->remainingPackageToProduce
      , this->canAccessRemainingPackageToProduce);
    assert(this->producers[index]);
  }
  // Repartidor
  this->dispatcher = new DispatcherTest(this->dispatcherDelay);
  // Se crea la cola con la capacidad maxima establecida
  this->dispatcher->createOwnQueue(this->queueCapacity);
  // Create each consumer
  // Solo son hios en memoria, aun no se han creados como elementos aparte
  this->consumers.resize(this->consumerCount);
  for (size_t index = 0; index < this->consumerCount; ++index) {
    this->consumers[index] = new ConsumerTest(this->consumerDelay);
    assert(this->consumers[index]);
    // El que consume de una cola es el dueño de sus colas
    // La coal puede estar acotada
    this->consumers[index]->createOwnQueue(this->queueCapacity);
  }
  // Inicializacion del repartidor y necesita saber la cantidad de consumidores
  // para saber a donde redeccionar los paquetes
  this->assembler = new AssemblerTest(this->consumerDelay,
      this->packageLossProbability, this->consumerCount);
  // Cola que puede estar aoctada
  this->assembler->createOwnQueue(this->queueCapacity);
}

// Conectelos entre ellos (flechas rojas)
void ProducerConsumerTest::connectQueues() {
  // Cada productor debe poner su trabajo en la cola del ensamblador
  // Producer push network messages to the dispatcher queue
  // EL productor no es dueño de la cola donde produce, solo las usa
  for (size_t index = 0; index < this->producerCount; ++index) {
    this->producers[index]->setProducingQueue(
        this->assembler->getConsumingQueue());
  }
  // Dispatcher delivers to each consumer, and they should be registered
  for (size_t index = 0; index < this->consumerCount; ++index) {
    this->dispatcher->registerRedirect(index + 1
      , this->consumers[index]->getConsumingQueue());
      // Los hilos no se comunican entre ellos, todos se hace por colas
  }
  // Assembler returns packages that were not lost to the dispatcher
  this->assembler->setProducingQueue(this->dispatcher->getConsumingQueue());
}

// Mandarlo a correr
void ProducerConsumerTest::startThreads() {
  // Se inicializa cada productor como un hilo aparte
  for (size_t index = 0; index < this->producerCount; ++index) {
    this->producers[index]->startThread();
  }
  this->dispatcher->startThread();
  // Cada uno de los consumidores tambien trabaja en un hilo aparte
  for (size_t index = 0; index < this->consumerCount; ++index) {
    this->consumers[index]->startThread();
  }
  this->assembler->startThread();
}

// Hacer join
void ProducerConsumerTest::joinThreads() {
  // Se espera a que todos los productores terminen su trabajo
  for (size_t index = 0; index < this->producerCount; ++index) {
    this->producers[index]->waitToFinish();
  }
  this->dispatcher->waitToFinish();
  for (size_t index = 0; index < this->consumerCount; ++index) {
    this->consumers[index]->waitToFinish();
  }
  this->assembler->waitToFinish();
}
