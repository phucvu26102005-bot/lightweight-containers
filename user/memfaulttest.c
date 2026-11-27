#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/riscv.h"
#include "kernel/sysinfo.h"
#include "user/user.h"

#define REQUEST_PAGES        768
#define PROCESS_LIMIT        4
#define PHASE_TICKS          180
#define TIMEOUT_STATUS       43
#define WATCHDOG_GRACE_TICKS 20
#define EXEC_OK              42

enum mode { CONTROL, QUOTA, PHYSICAL, WATCHDOG };

void memhog_supervised(int, int) __attribute__((noreturn));

// Keep the replacement ELF larger than the physical reserve.
static volatile char exec_image[REQUEST_PAGES * PGSIZE];

struct sample {
  struct sysinfo sys;
  struct container_info container;
};

struct observation {
  struct sample after;
  int refused;
  int preserved;
};

static int
sample(int id, struct sample *s)
{
  return sysinfo(&s->sys) == 0 && cont_info(id, &s->container) == 0;
}

static void
print_sample(const char *stage, struct sample *s)
{
  printf(
    "MF_SAMPLE %s free=%lu nproc=%lu pages_used=%d proc_count=%d max_pages=%d max_proc=%d cpu_quota=%lu\n",
    stage, s->sys.freemem / PGSIZE, s->sys.nproc, s->container.pages_used,
    s->container.proc_count, s->container.max_pages, s->container.max_proc,
    s->container.cpu_quota_ticks);
}

static void
worker(int which, int id, int gate, int output)
{
  const int bytes = REQUEST_PAGES * PGSIZE;
  struct observation result = {0};
  struct sample before;
  char signal;
  volatile char sentinel = 49;
  volatile char *region = 0;

  if (cont_enter(id) < 0)
    exit(1);
  if (which == 1) {
    struct sample old, grown;
    if (!sample(id, &old))
      exit(1);
    // Verify eager charging before any user access. Shrinking leaves
    // intermediate page tables available for the rollback measurement.
    char *p = sbrk(bytes);
    if (p == SBRK_ERROR || !sample(id, &grown) ||
        grown.container.pages_used !=
          old.container.pages_used + REQUEST_PAGES ||
        sbrk(-bytes) == SBRK_ERROR)
      exit(1);
  } else if (which == 2) {
    region = sbrk(bytes);
    if (region == (char *)SBRK_ERROR)
      exit(1);
    for (int i = 0; i < REQUEST_PAGES; i++)
      region[i * PGSIZE] = 49;
  } else if (which == 4) {
    struct container_info old, reserved;
    if (cont_info(id, &old) < 0)
      exit(1);
    region = sbrklazy(PGSIZE);
    if (region == SBRK_ERROR || sbrk(0) != region + PGSIZE ||
        cont_info(id, &reserved) < 0 || reserved.pages_used != old.pages_used)
      exit(1);
    printf("MF_LAZY target=%p\n", (void *)region);
  }

  char *oldbreak = sbrk(0);
  if (write(output, "R", 1) != 1 || read(gate, &signal, 1) != 1 ||
      signal != 'P' || !sample(id, &before) ||
      write(output, &before, sizeof(before)) != sizeof(before) ||
      read(gate, &signal, 1) != 1 || signal != 'G')
    exit(1);
  close(gate);

  if (which == 1) {
    result.refused = sbrk(bytes) == SBRK_ERROR;
    result.preserved =
      sentinel == 49 &&
      sbrk(0) == (result.refused ? oldbreak : oldbreak + bytes);
    if (!result.refused && sbrk(-bytes) == SBRK_ERROR)
      exit(1);
  } else if (which == 2) {
    int status;
    int child = fork();
    if (child == 0)
      exit(region[0] == 49 && region[(REQUEST_PAGES - 1) * PGSIZE] == 49 ? 0
                                                                         : 1);
    result.refused = child < 0;
    // A failed fork must leave no waitable child.
    int reaped = wait(&status);
    result.preserved =
      region[0] == 49 && region[(REQUEST_PAGES - 1) * PGSIZE] == 49 &&
      (result.refused ? reaped == -1 : reaped == child && status == 0);
  } else if (which == 3) {
    char fd[] = {'0' + output / 10, '0' + output % 10, 0};
    char container[] = {'0' + id / 10, '0' + id % 10, 0};
    char *args[] = {"memfaulttest", "--exec-image", fd, container, 0};
    result.refused = exec("/memfaulttest", args) < 0;
    result.preserved = sentinel == 49 && sbrk(0) == oldbreak;

  } else {
    region[0] = 49;
    result.preserved = region[0] == 49;
  }

  if (!sample(id, &result.after) ||
      write(output, &result, sizeof(result)) != sizeof(result))
    exit(1);
  exit(0);
}

static void
close_pipe(int fd[2])
{
  for (int i = 0; i < 2; i++) {
    if (fd[i] >= 0) {
      close(fd[i]);
      fd[i] = -1;
    }
  }
}

static void
watchdog(int supervisor, int victim, int hog, int notice, uint start, int ticks)
{
  uint elapsed = uptime() - start;
  if (elapsed < (uint)ticks)
    pause(ticks - elapsed);
  // Both PIDs came from fork() in the host namespace. Keep the
  // watchdog in that namespace even though the victim enters a container.
  write(notice, "T", 1);
  close(notice);
  if (hog > 0)
    kill(hog);
  kill(victim);
  // Death of the two children normally wakes the supervisor via EOF or wait.
  // If it remains stuck, allow init to take over reaping after a short grace.
  pause(WATCHDOG_GRACE_TICKS);
  kill(supervisor);
  exit(TIMEOUT_STATUS);
}

static int
host_probe(void)
{
  char *page = sbrk(PGSIZE);
  if (page == SBRK_ERROR)
    return 0;
  *(volatile char *)page = 1;
  return sbrk(-PGSIZE) != SBRK_ERROR;
}

static int
run(int which, enum mode mode)
{
  const char *name = mode == CONTROL    ? "CONTROL"
                     : mode == QUOTA    ? "QUOTA"
                     : mode == PHYSICAL ? "PHYSICAL"
                                        : "WATCHDOG";
  int pressure = mode == PHYSICAL;
  int with_hog = pressure || mode == WATCHDOG;
  int reserve = which == 4 ? 0 : 512;
  int gate[2] = {-1, -1}, output[2] = {-1, -1};
  int command[2] = {-1, -1}, report[2] = {-1, -1}, notice[2] = {-1, -1};
  int id = -1, victim = -1, hog = -1, timer = -1;
  int status = 1, hog_status = 0, timer_status = 0, held = 0;
  int failed = 0, armed = 0, got_result = 0, started = 0, timed_out = 0;
  struct sample baseline, prepared, inspected, before, final, reaped;
  struct observation result = {0};
  char ready;

  printf("MF_PHASE M0%d %s\n", which, name);
  if (!host_probe() || !sample(0, &baseline)) {
    printf("MF_RESULT M0%d mode=%s status=FAIL reason=baseline\n", which, name);
    return 1;
  }
  print_sample("B0_HOST", &baseline);
  id = cont_create(mode == QUOTA && which == 2 ? 1 : PROCESS_LIMIT);
  if (id < 0 || cont_setroot(id, "/") < 0 || cont_set_mem(id, 0) < 0 ||
      pipe(gate) < 0 || pipe(output) < 0 || pipe(notice) < 0 ||
      (with_hog && (pipe(command) < 0 || pipe(report) < 0)))
    goto setup_failed;

  victim = fork();
  if (victim == 0) {
    close(gate[1]);
    close(output[0]);
    close_pipe(command);
    close_pipe(report);
    close_pipe(notice);
    worker(which, id, gate[0], output[1]);
  }
  if (victim < 0)
    goto setup_failed;
  close(gate[0]);
  gate[0] = -1;
  close(output[1]);
  output[1] = -1;

  if (with_hog) {
    hog = fork();
    if (hog == 0) {
      close_pipe(gate);
      close_pipe(output);
      close(command[1]);
      close(report[0]);
      close_pipe(notice);
      memhog_supervised(command[0], report[1]);
    }
    if (hog < 0)
      goto setup_failed;
    close(command[0]);
    command[0] = -1;
    close(report[1]);
    report[1] = -1;
  }

  int supervisor = getpid();
  uint start = uptime();
  int ticks = mode == WATCHDOG ? 15 : PHASE_TICKS;
  timer = fork();
  if (timer == 0) {
    close_pipe(gate);
    close_pipe(output);
    close_pipe(command);
    close_pipe(report);
    close(notice[0]);
    watchdog(supervisor, victim, hog, notice[1], start, ticks);
  }
  if (timer < 0)
    goto setup_failed;
  close(notice[1]);
  notice[1] = -1;
  printf("MF_WATCHDOG pid=%d worker=%d hog=%d deadline_ticks=%d\n", timer,
         victim, hog, ticks);

  if (read(output[0], &ready, 1) != 1 || ready != 'R' || !sample(id, &prepared))
    goto setup_failed;
  print_sample("B1", &prepared);
  if (mode == QUOTA && which != 2 &&
      cont_set_mem(id, prepared.container.pages_used) < 0)
    goto setup_failed;

  if (with_hog) {
    if (write(command[1], pressure ? "S" : "T", 1) != 1 ||
        read(report[0], &held, sizeof(held)) != sizeof(held) ||
        !sample(id, &inspected))
      goto setup_failed;
    print_sample("RESERVE", &inspected);
    if (pressure && (held <= 0 || inspected.sys.freemem / PGSIZE > 512))
      goto cleanup;
    if (mode == WATCHDOG &&
        (held != 16 || inspected.sys.freemem / PGSIZE <= 512))
      goto setup_failed;
    if (pressure && which == 4 &&
        (write(command[1], "Z", 1) != 1 ||
         read(report[0], &held, sizeof(held)) != sizeof(held)))
      goto setup_failed;
  }

  if (!sample(id, &inspected) || write(gate[1], "P", 1) != 1 ||
      read(output[0], &before, sizeof(before)) != sizeof(before))
    goto setup_failed;
  print_sample("B2", &before);

  if (pressure) {
    uint64 free = before.sys.freemem / PGSIZE;
    armed = before.container.max_pages == 0 &&
            before.container.cpu_quota_ticks == 0 &&
            before.container.proc_count == 1 &&
            before.container.proc_count < before.container.max_proc &&
            before.sys.nproc < NPROC && held > 0 && free <= reserve &&
            (which == 4 || free >= 16) &&
            (which != 2 || before.container.pages_used >= REQUEST_PAGES) &&
            before.sys.freemem == inspected.sys.freemem &&
            before.sys.nproc == inspected.sys.nproc;
    if (!armed)
      goto cleanup;
  } else {
    int expected_pages =
      mode == QUOTA && which != 2 ? prepared.container.pages_used : 0;
    int expected_procs = mode == QUOTA && which == 2 ? 1 : PROCESS_LIMIT;
    if (before.container.pages_used != prepared.container.pages_used ||
        before.container.max_pages != expected_pages ||
        before.container.max_proc != expected_procs ||
        before.container.proc_count != 1 ||
        before.container.cpu_quota_ticks != 0 || before.sys.nproc >= NPROC)
      goto setup_failed;
  }
  if (mode == WATCHDOG) {
    // Exercise the timeout/EOF path in RAM-rich conditions with the worker
    // parked at its second barrier. This phase never sends 'G'.
    if (read(output[0], &ready, 1) != 0)
      goto setup_failed;
    goto cleanup;
  }
  if (write(gate[1], "G", 1) != 1)
    goto setup_failed;
  started = 1;
  got_result = read(output[0], &result, sizeof(result)) == sizeof(result);
  if (got_result) {
    print_sample("B3", &result.after);
    printf("MF_OPERATION refused=%d preserved=%d\n", result.refused,
           result.preserved);
  }
  goto cleanup;

setup_failed:
  failed = 1;
cleanup:
  // If the operation was never released, communicate cancellation via EOF.
  // Keep the other pipe pages resident until the post-reap sample.
  if (!started)
    close_pipe(gate);

  while (victim > 0) {
    int child_status;
    int pid = wait(&child_status);
    if (pid <= 0) {
      failed = 1;
      break;
    }
    if (pid == victim) {
      status = child_status;
      victim = -1;
    } else if (pid == timer) {
      timer_status = child_status;
      timer = -1;
    } else if (pid == hog) {
      hog_status = child_status;
      hog = -1;
      armed = 0;
    } else {
      failed = 1;
      break;
    }
  }
  int reaped_ok = id > 0 && sample(id, &reaped);
  if (reaped_ok) {
    print_sample(which == 4 && started && !got_result ? "B3_REAPED" : "REAPED",
                 &reaped);
    if (reaped.container.pages_used || reaped.container.proc_count)
      failed = 1;
  } else {
    failed = 1;
  }

  close_pipe(gate);
  close_pipe(output);
  close_pipe(command); // The hog shrinks and exits upon EOF.
  close_pipe(report);
  while (hog > 0) {
    int child_status;
    int pid = wait(&child_status);
    if (pid <= 0) {
      failed = 1;
      break;
    }
    if (pid == hog) {
      hog_status = child_status;
      hog = -1;
    } else if (pid == timer) {
      timer_status = child_status;
      timer = -1;
    } else {
      failed = 1;
      break;
    }
  }
  if (timer > 0) {
    kill(timer);
    if (wait(&timer_status) != timer)
      failed = 1;
  }
  if (notice[1] >= 0) {
    close(notice[1]);
    notice[1] = -1;
  }
  if (notice[0] >= 0)
    timed_out = read(notice[0], &ready, 1) == 1 && ready == 'T';
  close_pipe(notice);

  if (timed_out && mode != WATCHDOG)
    failed = 1;
  if (mode != WATCHDOG && hog_status != 0)
    failed = 1;
  if (mode == WATCHDOG &&
      (!timed_out || status != -1 || hog_status != -1 || started))
    failed = 1;
  if (started && !timed_out) {
    int expect_error = mode != CONTROL;
    int lazy_death = which == 4 && expect_error && !got_result;
    int pressure_missed =
      pressure && ((got_result && result.preserved && !result.refused) ||
                   (which == 3 && status == EXEC_OK));

    if (pressure_missed || (pressure && !armed)) {
      armed = 0;
    } else if (lazy_death) {
      if (status != -1 || !reaped_ok ||
          reaped.sys.nproc + 1 != before.sys.nproc)
        failed = 1;
    } else {
      int replaced = which == 3 && mode == CONTROL;
      int page_delta = which == 4 && !expect_error ? 1 : 0;
      if (!got_result || !result.preserved || result.refused != expect_error ||
          status != (replaced ? EXEC_OK : 0) ||
          result.after.container.pages_used !=
            before.container.pages_used + page_delta ||
          result.after.container.proc_count != before.container.proc_count ||
          result.after.sys.nproc != before.sys.nproc ||
          (!page_delta && result.after.sys.freemem != before.sys.freemem))
        failed = 1;
    }
  }

  int host_ok = host_probe();
  int final_ok = sample(0, &final);
  if (final_ok)
    print_sample("B4_HOST", &final);
  int restored = final_ok && final.sys.nproc == baseline.sys.nproc &&
                 final.sys.freemem == baseline.sys.freemem &&
                 final.container.pages_used == baseline.container.pages_used &&
                 final.container.proc_count == baseline.container.proc_count;
  if (!host_ok || !restored)
    failed = 1;
  printf(
    "MF_CLEANUP host=%d restored=%d worker_status=%d hog_status=%d watchdog_status=%d timeout=%d held=%d\n",
    host_ok, restored, status, hog_status, timer_status, timed_out, held);
  if (pressure)
    printf("MF_PHYSICAL armed=%d started=%d result=%d evidence=GDB_REQUIRED\n",
           armed, started, got_result);
  printf("MF_RESULT M0%d mode=%s status=%s\n", which, name,
         failed     ? "FAIL"
         : pressure ? "INCONCLUSIVE"
                    : "PASS");
  return failed ? 1 : pressure ? 2 : 0;
}

int
main(int argc, char **argv)
{
  if (argc == 4 && strcmp(argv[1], "--exec-image") == 0) {
    struct observation result = {0};
    exec_image[sizeof(exec_image) - 1] = 49;
    result.preserved = exec_image[sizeof(exec_image) - 1] == 49;
    if (!sample(atoi(argv[3]), &result.after) ||
        write(atoi(argv[2]), &result, sizeof(result)) != sizeof(result))
      exit(1);
    exit(EXEC_OK);
  }
  if ((argc != 2 && argc != 3) || strlen(argv[1]) != 1 || argv[1][0] < '1' ||
      argv[1][0] > '4') {
    fprintf(
      2, "usage: memfaulttest {1|2|3|4} [control|quota|physical|watchdog]\n");
    exit(1);
  }
  int which = argv[1][0] - '0';
  int physical = argc == 3 && strcmp(argv[2], "physical") == 0;
  if (argc == 3 && !physical) {
    if (strcmp(argv[2], "control") == 0)
      exit(run(which, CONTROL));
    if (strcmp(argv[2], "quota") == 0)
      exit(run(which, QUOTA));
    if (strcmp(argv[2], "watchdog") == 0)
      exit(run(which, WATCHDOG));
    exit(1);
  }
  int control = run(which, CONTROL);
  int quota = run(which, QUOTA);
  if (control || quota) {
    if (physical)
      printf(
        "MF_RESULT M0%d mode=PHYSICAL status=INCONCLUSIVE reason=controls\n",
        which);
    exit(1);
  }
  exit(physical ? run(which, PHYSICAL) : 0);
}
