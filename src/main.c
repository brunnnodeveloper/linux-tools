#include "lt.h"
#include <limits.h>
#include <sys/statvfs.h>
#include <sys/utsname.h>
#ifdef WITH_ASM
extern long kernel_pid(void);
#else
static long kernel_pid(void) { return getpid(); }
#endif

static int help(int status) {
  fprintf(
      status ? stderr : stdout,
      "linux-tools  |  Linux kernel lab\n"
      "  lt dashboard [count [ms]]   CPU, memory, disk, network and processes\n"
      "  lt network [count [ms]]     local interface rates\n"
      "  lt processes [filter]       largest RSS, subsequence filter\n"
      "  lt system                   kernel version, PID and root filesystem\n"
      "  lt security                 visible kernel protection settings\n"
      "  lt sockets                  kernel socket counters\n"
      "  lt pcap FILE                offline Ethernet capture summary\n"
      "  lt logs FILE                authentication log summary\n"
      "  lt grep TEXT DIR            literal text search in short lines\n"
      "  lt find TERM DIR            filename subsequence search\n"
      "  lt session                  dashboard and shell in tmux\n"
      "Use count 0 for continuous sampling. Interval range 100 to 60000 ms.\n");
  return status;
}
static int number(const char *s, int min, int max) {
  char *end;
  long v = strtol(s, &end, 10);
  return end == s || *end || v < min || v > max ? -1 : (int)v;
}
int main(int argc, char **argv) {
  if (argc == 1)
    return help(0);
  const char *cmd = argv[1];
#define IS(s) (strcmp(cmd, s) == 0)
  if (argc == 2 && (IS("--help") || (IS("ajuda") || IS("help"))))
    return help(0);
  if (argc <= 4 &&
      ((IS("painel") || IS("dashboard")) || (IS("rede") || IS("network")))) {
    int n = argc > 2 ? number(argv[2], 0, 1000000) : 1,
        ms = argc > 3 ? number(argv[3], 100, 60000) : 1000;
    if (n < 0 || ms < 0)
      return help(2);
    return monitor((IS("painel") || IS("dashboard")), n, ms);
  }
  if (argc <= 3 && (IS("processos") || IS("processes")))
    return tasks(argv[2], 10);
  if (argc == 4 &&
      ((IS("buscar") || IS("grep")) || (IS("achar") || IS("find"))) && *argv[2])
    return search(argv[2], argv[3], (IS("achar") || IS("find")));
  if (argc == 3 && IS("pcap"))
    return pcap_summary(argv[2]);
  if (argc == 2 && IS("sockets")) {
    FILE *f = fopen("/proc/net/sockstat", "r");
    if (!f) {
      perror("sockstat");
      return 1;
    }
    char line[512];
    while (fgets(line, sizeof line, f))
      fputs(line, stdout);
    int rc = ferror(f);
    fclose(f);
    return rc ? 1 : 0;
  }
  if (argc == 3 && IS("logs"))
    return logs(argv[2]);
  if (argc != 2)
    return help(2);
  if ((IS("seguranca") || IS("security")))
    return security();
  if ((IS("sistema") || IS("system"))) {
    struct utsname u;
    struct statvfs v;
    if (uname(&u) || statvfs("/", &v)) {
      perror("system");
      return 1;
    }
    long pid = kernel_pid();
    printf("%s %s · %s · PID %ld · online CPUs %ld\n", u.sysname, u.release,
           u.machine, pid, sysconf(_SC_NPROCESSORS_ONLN));
    printf("/  %.2f GiB available of %.2f GiB\n",
           (double)v.f_bavail * v.f_frsize / 1073741824,
           (double)v.f_blocks * v.f_frsize / 1073741824);
    return pid != getpid();
  }
  if ((IS("sessao") || IS("session"))) {
    char path[PATH_MAX];
    ssize_t len = readlink("/proc/self/exe", path, sizeof path - 1);
    if (len < 0 || len == (ssize_t)sizeof path - 1)
      return 1;
    path[len] = 0;
    execlp("tmux", "tmux", "new-session", path, "painel", "0", ";",
           "split-window", "-v", "-l", "5", (char *)NULL);
    perror("tmux");
    return 1;
  }
  return help(2);
}
