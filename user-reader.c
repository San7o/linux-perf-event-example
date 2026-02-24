// SPDX-License-Identifier: MIT
// Author:  Giovanni Santini
// Mail:    giovanni.santini@proton.me
// Github:  @San7o

#include <linux/perf_event.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
  struct perf_event_attr attr;
  int fd;
  uint64_t count;

  if (argc != 2)
  {
    fprintf(stderr, "Usage: %s pmu-type\n", argv[0]);
    return EXIT_FAILURE;
  }
  
  memset(&attr, 0, sizeof(attr));
  attr.type     = atoi(argv[1]);
  attr.config   = 0;
  attr.disabled = 0;
  attr.inherit  = 0;
  
  /*
  int syscall(SYS_perf_event_open, struct perf_event_attr *attr,
              pid_t pid, int cpu, int group_fd, unsigned long flags);
  */
  fd = syscall(__NR_perf_event_open, &attr, -1, 0, -1, 0);
  if (fd < 0)
  {
    perror("perf_event_open");
    return EXIT_FAILURE;
  }

  if (read(fd, &count, sizeof(count)) != sizeof(count))
  {
    perror("read");
    return 1;
  }

  printf("Current counter value: %lu\n", count);

  close(fd);
  return EXIT_SUCCESS;
}
