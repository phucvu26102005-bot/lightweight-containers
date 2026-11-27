#include "kernel/types.h"
#include "user/user.h"

#define PERIOD 20
#define DURATION 222
#define REPEATS 5
#define BATCH 5000

static void
worker(int ready, int gate, int result)
{
  uint deadline;
  uint64 count = 0;
  volatile uint64 work = 1;

  if (write(ready, "R", 1) != 1)
    exit(1);
  close(ready);
  if (read(gate, &deadline, sizeof(deadline)) != sizeof(deadline))
    exit(1);
  close(gate);

  while ((int)(deadline - (uint)uptime()) > 0) {
    for (int i = 0; i < BATCH; i++)
      work = work * 1664525ULL + 1013904223ULL;
    count += BATCH;
  }

  exit(write(result, &count, sizeof(count)) == sizeof(count) ? 0 : 1);
}

static void
group(int id, int workers, int ready, int gate, int result)
{
  int started, status, failed = 0;

  if (id > 0 && cont_enter(id) < 0)
    exit(1);
  for (started = 0; started < workers; started++) {
    int pid = fork();
    if (pid < 0)
      break;
    if (pid == 0)
      worker(ready, gate, result);
  }
  close(ready);
  close(gate);
  close(result);
  for (int i = 0; i < started; i++) {
    if (wait(&status) < 0 || status != 0)
      failed = 1;
  }
  exit(failed || started != workers);
}

static int
measure(int id, int quota, int workers, uint64 *total, uint *elapsed)
{
  int fds[3][2], opened = 0;
  int pid = -1, status, ready = 0, received = 0, armed = 0, failed = 1;
  uint start = 0, deadline;
  uint64 count;
  char signal;
  struct container_info info;

  *total = 0;
  *elapsed = 0;
  for (; opened < 3; opened++) {
    if (pipe(fds[opened]) < 0)
      goto close_pipes;
  }
  pid = fork();
  if (pid < 0)
    goto close_pipes;
  if (pid == 0) {
    close(fds[0][0]);
    close(fds[1][1]);
    close(fds[2][0]);
    group(id, workers, fds[0][1], fds[1][0], fds[2][1]);
  }

  close(fds[0][1]);
  close(fds[1][0]);
  close(fds[2][1]);
  while (read(fds[0][0], &signal, 1) == 1)
    ready++;
  close(fds[0][0]);
  if (ready == workers &&
      (id == 0 || cont_set_cpu(id, quota, PERIOD) == 0)) {
    armed = 1;
    start = uptime();
    deadline = start + DURATION;
    failed = 0;
    for (int i = 0; i < workers; i++) {
      if (write(fds[1][1], &deadline, sizeof(deadline)) != sizeof(deadline))
        failed = 1;
    }
  }
  // Closing the gate also releases workers if setup failed.
  close(fds[1][1]);

  while (read(fds[2][0], &count, sizeof(count)) == sizeof(count)) {
    *total += count;
    received++;
    if (count == 0)
      failed = 1;
  }
  close(fds[2][0]);
  if (wait(&status) != pid || status != 0)
    failed = 1;
  if (armed)
    *elapsed = (uint)uptime() - start;

  if (id > 0 && armed && cont_set_cpu(id, 0, PERIOD) < 0)
    failed = 1;
  if (id > 0 && (cont_info(id, &info) < 0 || info.proc_count != 0 ||
                 info.pages_used != 0))
    failed = 1;
  return failed || received != workers || *elapsed < DURATION;

close_pipes:
  for (int i = 0; i < opened; i++) {
    close(fds[i][0]);
    close(fds[i][1]);
  }
  return 1;
}

int
main(int argc, char **argv)
{
  int quota, workers, failures = 0;
  uint elapsed;
  uint64 host, total;

  if (argc != 3) {
    printf("usage: cpuovershoot {2|5|10} {1|2|3}\n");
    exit(1);
  }
  quota = atoi(argv[1]);
  workers = atoi(argv[2]);
  if ((quota != 2 && quota != 5 && quota != 10) ||
      workers < 1 || workers > 3)
    exit(1);

  printf("CPU_CONFIG quota=%d period=%d workers=%d duration=%d\n",
         quota, PERIOD, workers, DURATION);
  int host_failed = measure(0, 0, workers, &host, &elapsed);
  printf("CPU_HOST ticks=%u iterations=%lu status=%s\n", elapsed, host,
         host_failed ? "FAIL" : "PASS");
  if (host_failed) {
    printf("CPU_DONE failures=%d\n", REPEATS);
    exit(1);
  }

  for (int trial = 1; trial <= REPEATS; trial++) {
    int id = cont_create(workers + 1);
    int failed = 1;

    printf("CPU_TRIAL number=%d\n", trial);
    total = 0;
    elapsed = 0;
    if (id > 0 && cont_setroot(id, "/") == 0)
      failed = measure(id, quota, workers, &total, &elapsed);
    printf("CPU_RESULT ticks=%u iterations=%lu ratio_bp=%lu status=%s\n",
           elapsed, total, total * 10000 / host, failed ? "FAIL" : "PASS");
    failures += failed;
  }

  printf("CPU_DONE failures=%d\n", failures);
  exit(failures != 0);
}
