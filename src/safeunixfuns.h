#pragma once

#include <cstddef>
#include <cstdio>
#include <unistd.h>

inline static int prone_write(int __fd, const void *__buf, size_t __n, int attempts) {
  int written = 0;
  if (attempts <= 0) {
    while (written < __n) {
      int written_now = write(__fd, __buf, __n);
      if (written_now < 0) {
        perror("loop write");
      } else {
        written += written_now;
      }
    }
  } else {
    size_t tries = 0;
    while (tries < attempts && written < __n) {
      int written_now = write(__fd, __buf, __n);
      if (written_now < 0) {
        perror("loop write");
      } else {
        written += written_now;
      }
      tries++;
    }
    if (tries == attempts) {
      perror("prone_write");
      return -1;
    }
  }
  return 0;
}
