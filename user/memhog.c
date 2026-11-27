#include "kernel/types.h"
#include "kernel/riscv.h"
#include "kernel/sysinfo.h"
#include "user/user.h"

#define MAX_PAGES 32768
#define MAX_TICKS 600
#define RESERVE 512
#define DEEP_TICKS 8

// Upper bound for new Sv39 table pages over a contiguous batch. The
// existing image and eager heap already map the preceding page.
static int
table_pages(uint64 start, int batch)
{
  uint64 end = start + (batch - 1) * PGSIZE;
  return (end >> 21) - ((start - 1) >> 21) +
         (end >> 30) - ((start - 1) >> 30);
}

static int
grow(int target, int cap, uint start, int ticks, int *held)
{
  struct sysinfo info;
  char *end = sbrk(0);

  while ((uint)(uptime() - start) < (uint)ticks && *held < cap) {
    if (sysinfo(&info) < 0)
      return -1;
    int spare = info.freemem / PGSIZE;
    int batch = spare - target;
    if (batch > 256)
      batch = 256;
    if (batch > cap - *held)
      batch = cap - *held;
    uint64 next = PGROUNDUP((uint64)end);
    while (batch > 0 && batch + table_pages(next, batch) > spare - target)
      batch--;
    if (batch <= 0)
      break;

    char *p = sbrk(batch * PGSIZE);
    if (p == SBRK_ERROR)
      return -1;
    for (int i = 0; i < batch; i++)
      ((volatile char *)p)[i * PGSIZE] = 1;
    *held += batch;
    end = p + batch * PGSIZE;
  }
  return 0;
}

static int
release(int held)
{
  return held == 0 || sbrk(-held * PGSIZE) != SBRK_ERROR;
}

#ifdef MEMHOG_HARNESS
// Called only by a forked harness child over pipes created by its parent.
void
memhog_supervised(int input, int output)
{
  char command;
  int held = 0;
  uint start = uptime();

  if (read(input, &command, 1) != 1 ||
      (command != 'S' && command != 'T'))
    exit(1);
  int test = command == 'T';
  int cap = test ? 16 : MAX_PAGES;
  int ok = grow(RESERVE, cap, start, MAX_TICKS, &held) == 0 &&
           write(output, &held, sizeof(held)) == sizeof(held);
  if (ok && read(input, &command, 1) == 1) {
    ok = !test && command == 'Z' &&
         grow(0, cap, start, MAX_TICKS, &held) == 0 &&
         write(output, &held, sizeof(held)) == sizeof(held);
    // Bound the zero-reserve window even if the supervisor stops.
    if (ok)
      pause(DEEP_TICKS);
  }
  if (!release(held))
    ok = 0;
  exit(!ok);
}
#else
static int
number(const char *arg, int max)
{
  int value = 0;

  if (!*arg)
    return -1;
  for (; *arg; arg++) {
    int digit = *arg - '0';
    if (digit < 0 || digit > 9 || value > (max - digit) / 10)
      return -1;
    value = value * 10 + digit;
  }
  return value;
}

int
main(int argc, char **argv)
{
  if (argc != 4) {
    fprintf(2, "usage: memhog free-pages max-pages ticks\n");
    exit(1);
  }
  int target = number(argv[1], MAX_PAGES);
  int cap = number(argv[2], MAX_PAGES);
  int ticks = number(argv[3], MAX_TICKS);
  if (target < RESERVE || cap < 1 || ticks < 1) {
    fprintf(2, "memhog: require free-pages >= 512 and positive page/tick limits\n");
    exit(1);
  }

  struct sysinfo info;
  int held = 0;
  uint start = uptime();
  int ok = grow(target, cap, start, ticks, &held) == 0 &&
           sysinfo(&info) == 0;
  if (ok)
    printf("MEMHOG target=%d held=%d remaining=%lu timeout_ticks=%d\n",
           target, held, info.freemem / PGSIZE, ticks);
  uint elapsed = uptime() - start;
  if (ok && elapsed < (uint)ticks)
    pause(ticks - elapsed);
  if (!release(held))
    ok = 0;
  exit(!ok);
}
#endif
