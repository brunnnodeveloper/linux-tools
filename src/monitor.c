#include "lt.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <net/if.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/statvfs.h>
#include <time.h>

typedef struct {
  char name[IF_NAMESIZE];
  u64 rx, tx, drop_rx, drop_tx;
} Link;
typedef struct {
  u64 busy, idle, in, out;
  bool vm;
  Link links[128];
  size_t n;
  struct timespec when;
} Sample;
static int sample(Sample *s, bool cpu) {
  *s = (Sample){0};
  if (cpu) {
    FILE *f = fopen("/proc/stat", "r");
    if (!f) {
      perror("/proc/stat");
      return 1;
    }
    u64 user, nice, sys, idle, wait, irq, soft, steal;
    int fields = fscanf(f, "cpu %llu %llu %llu %llu %llu %llu %llu %llu", &user,
                        &nice, &sys, &idle, &wait, &irq, &soft, &steal);
    fclose(f);
    if (fields != 8) {
      fputs("Formato de /proc/stat inesperado\n", stderr);
      return 1;
    }
    s->busy = user + nice + sys + irq + soft + steal;
    s->idle = idle + wait;
    f = fopen("/proc/vmstat", "r");
    if (f) {
      char buf[256];
      bool got_in = false;
      while (fgets(buf, sizeof buf, f)) {
        if (sscanf(buf, "pgpgin %llu", &s->in) == 1)
          got_in = true;
        if (sscanf(buf, "pgpgout %llu", &s->out) == 1) {
          s->vm = got_in;
          break;
        }
      }
      fclose(f);
    }
  }
  FILE *f = fopen("/proc/net/dev", "r");
  if (!f) {
    perror("/proc/net/dev");
    return 1;
  }
  char line[1024];
  while (fgets(line, sizeof line, f)) {
    char *sep = strrchr(line, ':');
    if (!sep)
      continue;
    *sep = 0;
    char *name = line;
    while (isspace((unsigned char)*name))
      name++;
    if (strlen(name) >= IF_NAMESIZE)
      continue;
    if (s->n == 128) {
      fputs("Limite de 128 interfaces\n", stderr);
      break;
    }
    Link *l = &s->links[s->n];
    if (sscanf(sep + 1, "%llu %*s %*s %llu %*s %*s %*s %*s %llu %*s %*s %llu",
               &l->rx, &l->drop_rx, &l->tx, &l->drop_tx) == 4) {
      strcpy(l->name, name);
      s->n++;
    }
  }
  fclose(f);
  return clock_gettime(CLOCK_MONOTONIC, &s->when) != 0;
}
static void memory(void) {
  FILE *f = fopen("/proc/meminfo", "r");
  if (!f) {
    puts("RAM indisponível");
    return;
  }
  char line[256];
  u64 total = 0, avail = 0;
  while (fgets(line, sizeof line, f)) {
    if (sscanf(line, "MemTotal: %llu", &total) == 1)
      continue;
    if (sscanf(line, "MemAvailable: %llu", &avail) == 1 && total >= avail) {
      printf("RAM  %.1f / %.1f MiB em uso (estimativa)\n",
             (total - avail) / 1024., total / 1024.);
      break;
    }
  }
  fclose(f);
  f = fopen("/proc/loadavg", "r");
  double x, y, z;
  if (f) {
    if (fscanf(f, "%lf %lf %lf", &x, &y, &z) == 3)
      printf("Carga  1 min %.2f   5 min %.2f   15 min %.2f\n", x, y, z);
    fclose(f);
  }
}
static void report(const Sample *a, const Sample *b, bool full) {
  double dt = b->when.tv_sec - a->when.tv_sec +
              (b->when.tv_nsec - a->when.tv_nsec) / 1e9;
  if (full) {
    u64 busy = b->busy - a->busy, total = busy + b->idle - a->idle;
    if (b->busy >= a->busy && b->idle >= a->idle && total)
      printf("CPU  %.1f%% ocupada\n", 100. * busy / total);
    else
      puts("CPU  sem delta válido");
    memory();
    if (dt > 0 && a->vm && b->vm && b->in >= a->in && b->out >= a->out)
      printf("VM   pgpgin %.1f KiB/s   pgpgout %.1f KiB/s\n",
             (b->in - a->in) / dt, (b->out - a->out) / dt);
  }
  printf("\nREDE · %.3f s     RX KiB/s    TX KiB/s    descartes RX/TX no "
         "intervalo\n",
         dt);
  for (size_t i = 0; i < b->n; i++) {
    const Link *v = &b->links[i];
    safe(v->name);
    printf("%*s", 16 - (int)strlen(v->name), "");
    size_t j = 0;
    while (j < a->n && strcmp(v->name, a->links[j].name))
      j++;
    if (j == a->n) {
      puts("nova interface");
      continue;
    }
    const Link *u = &a->links[j];
    if (dt <= 0 || v->rx < u->rx || v->tx < u->tx || v->drop_rx < u->drop_rx ||
        v->drop_tx < u->drop_tx) {
      puts("contadores reiniciados");
      continue;
    }
    printf("%11.2f %11.2f    %llu/%llu\n", (v->rx - u->rx) / 1024. / dt,
           (v->tx - u->tx) / 1024. / dt, v->drop_rx - u->drop_rx,
           v->drop_tx - u->drop_tx);
  }
}
int monitor(bool full, int count, int ms) {
  Sample a, b;
  const bool panel = full;
  bool interactive = !count && isatty(0) && isatty(1);
  bool controls = false;
  if (sample(&a, full))
    return 1;
  for (;;) {
    struct timespec delay = {ms / 1000, (ms % 1000) * 1000000L};
    if (interactive) {
      struct pollfd input = {.fd = 0, .events = POLLIN};
      int ready = poll(&input, 1, ms);
      if (ready < 0) {
        if (errno == EINTR)
          continue;
        return 1;
      }
      if (ready) {
        char cmd[32];
        if (!fgets(cmd, sizeof cmd, stdin) || cmd[0] == 'q')
          return 0;
        if (panel) {
          if (cmd[0] == 'r')
            full = false;
          if (cmd[0] == 'p')
            full = true;
        }
        if (cmd[0] == 's')
          controls = !controls;
      }
    } else
      while (nanosleep(&delay, &delay) < 0)
        if (errno != EINTR)
          return 1;
    if (sample(&b, panel))
      return 1;
    if (isatty(STDOUT_FILENO) && count == 0)
      printf("\033[H\033[2J");
    if (controls)
      security();
    else {
      printf("LINUX TOOLS   |   %s\n", full ? "PAINEL" : "INTERFACES");
      report(&a, &b, full);
      if (full) {
        struct statvfs fs;
        if (!statvfs("/", &fs))
          printf("\nDISCO /   %.2f GiB disponíveis\n",
                 fs.f_bavail * (double)fs.f_frsize / 1073741824);
        struct winsize ws;
        int rows = 10;
        if (interactive && !ioctl(1, TIOCGWINSZ, &ws) && ws.ws_row)
          rows = (int)ws.ws_row - 14 - (int)b.n;
        if (rows > 0 && tasks(NULL, (size_t)rows))
          return 1;
      }
    }
    if (interactive)
      puts(panel ? "[p] painel   [r] rede   [s] segurança   [q] sair   + Enter"
                 : "[s] segurança   [q] sair   + Enter");
    fflush(stdout);
    if (count && !--count)
      break;
    a = b;
  }
  return 0;
}
