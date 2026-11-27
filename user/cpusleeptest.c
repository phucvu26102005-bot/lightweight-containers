#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "kernel/fs.h"
#include "kernel/stat.h"
#include "user/user.h"

#define DIR        "/f3-sample"
#define SHARED     DIR "/shared"
#define CONTROL    DIR "/control"
#define BYTES      (MAXFILE * BSIZE)
#define REPEATS    3
#define SAMPLES    4
#define PERIOD     20
#define WAIT_LIMIT 40

static int
make_file(const char *path, int blocks)
{
  char buf[BSIZE];
  int fd = open(path, O_CREATE | O_WRONLY);
  int failed = fd < 0;

  if (failed)
    return -1;
  memset(buf, 'F', sizeof(buf));
  for (int i = 0; i < blocks; i++) {
    if (write(fd, buf, sizeof(buf)) != sizeof(buf)) {
      failed = 1;
      break;
    }
  }
  close(fd);
  return failed ? -1 : 0;
}

static void
holder(int id, int gate, int notify)
{
  char token;
  char *buf = sbrklazy(BYTES);

  if (buf == SBRK_ERROR || cont_enter(id) < 0)
    exit(1);

  for (int i = 0; i < SAMPLES; i++) {
    int fd = open(SHARED, O_RDONLY);
    if (fd < 0 || read(gate, &token, 1) != 1 || write(notify, "R", 1) != 1)
      exit(1);
    // fileread() retains the inode sleeplock for this entire read.
    if (read(fd, buf, BYTES) != BYTES || buf[0] != 'F' || buf[BYTES - 1] != 'F')
      exit(1);
    close(fd);
  }
  exit(0);
}

static int
trial(int quota, int number, int shared, int control, uint *peak)
{
  int gate[2], notify[2], pid, status, failed = 1;
  char token;
  struct container_info info;
  struct stat st;
  int id = cont_create(1);

  *peak = 0;
  if (id < 0 || cont_setroot(id, "/") < 0 ||
      cont_set_cpu(id, quota, PERIOD) < 0 || pipe(gate) < 0)
    return 1;
  if (pipe(notify) < 0) {
    close(gate[0]);
    close(gate[1]);
    return 1;
  }
  pid = fork();
  if (pid == 0) {
    close(gate[1]);
    close(notify[0]);
    close(shared);
    close(control);
    holder(id, gate[0], notify[1]);
  }
  close(gate[0]);
  close(notify[1]);
  if (pid >= 0 && fstat(shared, &st) == 0) {
    printf("F3_TRIAL quota=%d trial=%d id=%d host=%d holder=%d inode=%u\n",
           quota, number, id, getpid(), pid, st.ino);
    failed = 0;
    for (int i = 1; i <= SAMPLES; i++) {
      uint start, other, elapsed;
      start = uptime();
      int control_ok = fstat(control, &st) == 0;
      other = uptime() - start;

      if (!control_ok || write(gate[1], "G", 1) != 1 ||
          read(notify[0], &token, 1) != 1) {
        failed = 1;
        break;
      }
      start = uptime();
      int shared_ok = fstat(shared, &st) == 0;
      elapsed = uptime() - start;
      printf(
        "F3_SAMPLE quota=%d trial=%d sample=%d shared=%u control=%u ok=%d\n",
        quota, number, i, elapsed, other, shared_ok);
      if (elapsed > *peak)
        *peak = elapsed;
      if (!shared_ok)
        failed = 1;
    }
  }
  // EOF lets a holder awaiting the next sample terminate on setup failure.
  close(gate[1]);
  close(notify[0]);
  if (pid >= 0 && (wait(&status) != pid || status != 0))
    failed = 1;
  int clean =
    cont_info(id, &info) == 0 && info.proc_count == 0 && info.pages_used == 0;
  printf("F3_RESULT quota=%d trial=%d peak=%u over40=%d cleanup=%d status=%s\n",
         quota, number, *peak, *peak > WAIT_LIMIT, clean,
         failed || !clean ? "FAIL" : "COMPLETE");
  return failed || !clean;
}

int
main(void)
{
  int shared = -1, control = -1, failures = 0;
  uint max_wait = 0;

  if (mkdir(DIR) < 0) {
    printf("F3_DONE setup=FAIL\n");
    exit(1);
  }
  if (make_file(SHARED, MAXFILE) < 0 || make_file(CONTROL, 1) < 0)
    failures++;
  if (!failures) {
    shared = open(SHARED, O_RDONLY);
    control = open(CONTROL, O_RDONLY);
    if (shared < 0 || control < 0)
      failures++;
  }
  printf("F3_CONFIG period=%d trials=%d samples=%d bytes=%d limit=%d\n", PERIOD,
         REPEATS, SAMPLES, (int)BYTES, WAIT_LIMIT);
  if (!failures) {
    for (int quota = 0; quota <= 1; quota++) {
      for (int i = 1; i <= REPEATS; i++) {
        uint peak;
        failures += trial(quota, i, shared, control, &peak);
        if (peak > max_wait)
          max_wait = peak;
      }
    }
  }
  if (shared >= 0)
    close(shared);
  if (control >= 0)
    close(control);
  unlink(SHARED);
  unlink(CONTROL);
  struct stat st;
  int clean = unlink(DIR) == 0 && stat(DIR, &st) < 0;
  printf("F3_DONE failures=%d peak=%u files_cleanup=%d\n", failures, max_wait,
         clean);
  exit(failures != 0 || !clean);
}
