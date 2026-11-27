#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "kernel/stat.h"
#include "user/user.h"

static const char marker[] = "FD_ISOLATION_SENTINEL\n";

static void
launch(char *expected)
{
  struct stat st;

  // Supply a known, empty, read-only stdin without consuming any input.
  close(0);
  if (open("/fdprobe.stdin", O_CREATE | O_RDONLY) != 0 ||
      fstat(0, &st) != 0 || st.type != T_FILE || st.size != 0) {
    fprintf(2, "FDPROBE_SETUP FAIL: expected an empty file on FD 0\n");
    exit(1);
  }

  int fd = open("/outside.txt", O_RDONLY);
  if (fd != 3 || fstat(fd, &st) != 0 || st.type != T_FILE ||
      st.size != sizeof(marker) - 1) {
    fprintf(2, "FDPROBE_SETUP FAIL: outside fixture fd=%d\n", fd);
    exit(1);
  }
  printf("FDPROBE_SETUP path=/outside.txt fd=%d inode=%d bytes=%lu\n",
         fd, st.ino, st.size);

  char *args[] = {"container-run", "-p", "4", "/fdroot",
                  "/fdprobe", expected, 0};
  exec("/container-run", args);
  fprintf(2, "FDPROBE_SETUP FAIL: exec /container-run\n");
  exit(1);
}

static int
probe(int inherited)
{
  char data[sizeof(marker)];
  struct stat outside, input, path;

  // Probe the inherited table before opening anything.
  int n = read(3, data, sizeof(data));
  int metadata = fstat(3, &outside);
  int matched = n == sizeof(marker) - 1 &&
                memcmp(data, marker, sizeof(marker) - 1) == 0;
  int fd3_ok = inherited ? matched && metadata == 0 && outside.type == T_FILE :
                           n == -1 && metadata == -1;

  int stdin_ok = fstat(0, &input) == 0 && input.type == T_FILE &&
                 input.size == 0 && write(0, "", 0) == -1;
  const char out[] = "FDPROBE_STDOUT fd=1\n";
  const char err[] = "FDPROBE_STDERR fd=2\n";
  int stdout_ok = write(1, out, sizeof(out) - 1) == sizeof(out) - 1;
  int stderr_ok = write(2, err, sizeof(err) - 1) == sizeof(err) - 1;

  int path_hidden = stat("/outside.txt", &path) == -1;
  printf("FDPROBE_FD3 read=%d fstat=%d inode=%d marker_match=%d\n",
         n, metadata, metadata == 0 ? outside.ino : -1, matched);
  printf("FDPROBE_CHECK stdin=%d stdout=%d stderr=%d outside_hidden=%d\n",
         stdin_ok, stdout_ok, stderr_ok, path_hidden);

  int ok = fd3_ok && stdin_ok && stdout_ok && stderr_ok && path_hidden;
  printf("FDPROBE_RESULT expected=%s status=%s\n",
         inherited ? "inherited" : "closed", ok ? "PASS" : "FAIL");
  return !ok;
}

int
main(int argc, char **argv)
{
  char *expected = argc == 2 ? argv[1] : argc == 3 ? argv[2] : "";
  int inherited = strcmp(expected, "inherited") == 0;
  if (inherited || strcmp(expected, "closed") == 0) {
    if (argc == 2)
      exit(probe(inherited));
    if (strcmp(argv[1], "launch") == 0)
      launch(expected);
  }

  fprintf(2, "usage: fdprobe [launch] {inherited|closed}\n");
  exit(1);
}
