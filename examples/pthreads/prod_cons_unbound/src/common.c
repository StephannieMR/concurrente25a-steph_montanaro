// Copyright 2021 Jeisson Hidalgo-Cespedes <jeisson.hidalgo@ucr.ac.cr> CC-BY-4

#include <stdlib.h>

#include "common.h"
#include <unistd.h>
#include <sys/time.h>

unsigned long random_between(unsigned long min, unsigned long max) {
  return min + (max > min ? (rand() % (max - min)) : 0);
}