// Copyright 2021 Jeisson Hidalgo-Cespedes <jeisson.hidalgo@ucr.ac.cr> CC-BY-4
#include <time.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/time.h>

#include "common.h"

int nanosleep(const struct timespec *req, struct timespec *rem);

unsigned long random_between(unsigned long min, unsigned long max) {
  return min + (max > min ? (rand() % (max - min)) : 0);  // NOLINT
}

void delay_milliseconds(unsigned long milliseconds) {
  struct timespec req;
  req.tv_sec = milliseconds / 1000;
  req.tv_nsec = (milliseconds % 1000) * 1000000L;
  nanosleep(&req, NULL);
}
