#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

#define LIFECYCLES 100

static int failures;

static void
check(int ok, char *name, char *reason)
{
  if (ok) {
    printf("PASS %s\n", name);
  } else {
    printf("FAIL %s: %s\n", name, reason);
    failures++;
  }
}

static int
new_rooted_container(void)
{
  int id = cont_create(0);

  if (id < 0)
    return -1;
  if (cont_setroot(id, "/c1") < 0) {
    cont_destroy(id);
    return -1;
  }
  return id;
}

static int
enter_and_exit(int id)
{
  int pid, status = -1;

  pid = fork();
  if (pid < 0)
    return -1;
  if (pid == 0) {
    if (cont_enter(id) < 0 || getpid() != 1)
      exit(1);
    exit(0);
  }
  if (wait(&status) != pid || status != 0)
    return -1;
  return 0;
}

static void
test_create_destroy_reuse(void)
{
  int first, second;

  first = cont_create(0);
  if (first < 0) {
    check(0, "create-destroy-reuse", "first cont_create failed");
    return;
  }
  if (cont_destroy(first) < 0) {
    check(0, "create-destroy-reuse", "cont_destroy rejected empty container");
    return;
  }
  second = cont_create(0);
  check(second == first, "create-destroy-reuse",
        "destroyed slot was not the next reusable slot");
  if (second >= 0)
    cont_destroy(second);
}

static void
test_inode_reuse_loop(void)
{
  int i, id, ok = 1;

  for (i = 0; i < LIFECYCLES; i++) {
    id = new_rooted_container();
    if (id < 0 || enter_and_exit(id) < 0 || cont_destroy(id) < 0) {
      ok = 0;
      if (id > 0)
        cont_destroy(id);
      break;
    }
  }
  check(ok, "100-create-enter-exit-destroy-cycles",
        "setup, enter/PID 1, wait, or destroy failed");
}

static void
test_destroy_with_live_process(void)
{
  int id = new_rooted_container();
  int ready[2], gate[2], pid, status = -1;
  char byte;
  int rejected, ok = 0;

  if (id < 0 || pipe(ready) < 0 || pipe(gate) < 0) {
    check(0, "destroy-live-process", "container or pipe setup failed");
    return;
  }
  pid = fork();
  if (pid == 0) {
    close(ready[0]);
    close(gate[1]);
    if (cont_enter(id) < 0 || write(ready[1], "R", 1) != 1 ||
        read(gate[0], &byte, 1) != 1)
      exit(1);
    exit(0);
  }
  close(ready[1]);
  close(gate[0]);
  if (pid > 0 && read(ready[0], &byte, 1) == 1) {
    rejected = cont_destroy(id) < 0;
    write(gate[1], "G", 1);
    if (wait(&status) == pid && status == 0 && rejected &&
        cont_destroy(id) == 0)
      ok = 1;
  }
  close(ready[0]);
  close(gate[1]);
  if (pid > 0 && !ok) {
    wait(&status);
    cont_destroy(id);
  }
  check(ok, "destroy-live-process",
        "destroy must fail while child lives and succeed after wait");
}

static void
test_destroy_zombie(void)
{
  int id = new_rooted_container();
  int done[2], pid, status = -1;
  char byte;
  int rejected, ok = 0;

  if (id < 0 || pipe(done) < 0) {
    check(0, "destroy-zombie-before-wait", "container or pipe setup failed");
    return;
  }
  pid = fork();
  if (pid == 0) {
    close(done[0]);
    if (cont_enter(id) < 0 || write(done[1], "D", 1) != 1)
      exit(1);
    exit(0);
  }
  close(done[1]);
  if (pid > 0 && read(done[0], &byte, 1) == 1) {
    pause(2);
    rejected = cont_destroy(id) < 0;
    if (wait(&status) == pid && status == 0 && rejected &&
        cont_destroy(id) == 0)
      ok = 1;
  }
  close(done[0]);
  if (pid > 0 && !ok) {
    wait(&status);
    cont_destroy(id);
  }
  check(ok, "destroy-zombie-before-wait",
        "zombie must count until wait reaps it");
}

static void
test_destroy_from_inside(void)
{
  int id = new_rooted_container();
  int pid, status = -1;
  int ok = 0;

  if (id >= 0) {
    pid = fork();
    if (pid == 0) {
      if (cont_enter(id) < 0)
        exit(2);
      exit(cont_destroy(id) == -1 ? 0 : 1);
    }
    if (pid > 0 && wait(&status) == pid && status == 0 &&
        cont_destroy(id) == 0)
      ok = 1;
    else if (pid > 0)
      wait(&status);
  }
  check(ok, "destroy-from-inside", "container member was allowed to destroy");
}

static void
test_double_destroy(void)
{
  int id = cont_create(0);
  int ok = id > 0 && cont_destroy(id) == 0 && cont_destroy(id) < 0;

  if (id > 0)
    cont_destroy(id);
  check(ok, "destroy-twice", "second destroy was not rejected");
}

static void
test_invalid_ids(void)
{
  int ids[] = {0, 8, -1, 0x7fffffff};
  int ok = 1;

  for (int i = 0; i < sizeof(ids) / sizeof(ids[0]); i++)
    if (cont_destroy(ids[i]) != -1)
      ok = 0;
  check(ok, "invalid-destroy-ids", "an invalid ID was not rejected");
}

static void
test_fresh_slot_state(void)
{
  struct container_info info;
  int id = cont_create(0);
  int pid, status = -1;
  int ok = 0;

  if (id < 0) {
    check(0, "fresh-slot-state", "cont_create failed");
    return;
  }
  if (cont_info(id, &info) == 0 && info.active && info.proc_count == 0 &&
      info.pages_used == 0 && info.max_pages == 0 &&
      info.cpu_quota_ticks == 0 && info.cpu_period_ticks == 20 &&
      cont_enter(id) < 0 && cont_setroot(id, "/c1") == 0) {
    pid = fork();
    if (pid == 0) {
      if (cont_enter(id) < 0)
        exit(2);
      exit(getpid() == 1 ? 0 : 1);
    }
    if (pid > 0 && wait(&status) == pid && status == 0 &&
        cont_destroy(id) == 0)
      ok = 1;
  }
  if (!ok)
    cont_destroy(id);
  check(ok, "fresh-slot-state",
        "root, default quotas, page accounting, or first virtual PID incorrect");
}

int
main(void)
{
  int fd = open("/c1", O_RDONLY);

  if (fd < 0) {
    printf("FAIL setup: /c1 missing; run setupc1 first\n");
    exit(1);
  }
  close(fd);

  test_create_destroy_reuse();
  test_inode_reuse_loop();
  test_destroy_with_live_process();
  test_destroy_zombie();
  test_destroy_from_inside();
  test_double_destroy();
  test_invalid_ids();
  test_fresh_slot_state();

  printf("Lifecycle tests: %d failure(s)\n", failures);
  exit(failures != 0);
}
