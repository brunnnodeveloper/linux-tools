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
      "linux-tools  |  laboratório do kernel Linux\n"
      "  lt painel [amostras [ms]]   CPU, memória, disco, rede e processos\n"
      "  lt rede [amostras [ms]]     tráfego local por interface\n"
      "  lt processos [filtro]       maiores RSS, busca por subsequência\n"
      "  lt sistema                  versão, PID e capacidade da raiz\n"
      "  lt seguranca                controles defensivos visíveis\n"
      "  lt pcap ARQUIVO             estatísticas de captura Ethernet offline\n"
      "  lt sockets                  contadores TCP e UDP do kernel\n"
      "  lt logs ARQUIVO             resumo de eventos de autenticação\n"
      "  lt buscar TEXTO PASTA       conteúdo literal, linhas até 4095 bytes\n"
      "  lt achar TERMO PASTA        nomes por subsequência\n"
      "  lt sessao                   abre painel e shell no tmux\n"
      "Use 0 amostras para repetir até Ctrl+C. Intervalo de 100 a 60000 ms.\n");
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
  if (argc == 2 && (IS("--help") || IS("ajuda")))
    return help(0);
  if (argc <= 4 && (IS("painel") || IS("rede"))) {
    int n = argc > 2 ? number(argv[2], 0, 1000000) : 1,
        ms = argc > 3 ? number(argv[3], 100, 60000) : 1000;
    if (n < 0 || ms < 0)
      return help(2);
    return monitor(IS("painel"), n, ms);
  }
  if (argc <= 3 && IS("processos"))
    return tasks(argv[2], 10);
  if (argc == 4 && (IS("buscar") || IS("achar")) && *argv[2])
    return search(argv[2], argv[3], IS("achar"));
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
  if (IS("seguranca"))
    return security();
  if (IS("sistema")) {
    struct utsname u;
    struct statvfs v;
    if (uname(&u) || statvfs("/", &v)) {
      perror("sistema");
      return 1;
    }
    long pid = kernel_pid();
    printf("%s %s · %s · PID %ld · CPUs online %ld\n", u.sysname, u.release,
           u.machine, pid, sysconf(_SC_NPROCESSORS_ONLN));
    printf("/  %.2f GiB disponíveis de %.2f GiB\n",
           (double)v.f_bavail * v.f_frsize / 1073741824,
           (double)v.f_blocks * v.f_frsize / 1073741824);
    return pid != getpid();
  }
  if (IS("sessao")) {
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
