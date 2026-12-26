#include "lt.h"
#include <ctype.h>
#include <dirent.h>
#include <fcntl.h>
#include <ftw.h>
#include <sys/stat.h>
extern bool fuzzy(const char *, const char *);
void safe(const char *s) {
  for (; *s; s++) {
    unsigned char c = *s;
    if (c < 32 || c == 127)
      putchar('?');
    else
      putchar(c);
  }
}
typedef struct {
  int pid;
  char name[128];
  u64 rss;
} Process;
int tasks(const char *filter, size_t rows) {
  DIR *dir = opendir("/proc");
  if (!dir) {
    perror("/proc");
    return 1;
  }
  Process top[10] = {0};
  size_t n = 0;
  struct dirent *e;
  while ((e = readdir(dir))) {
    if (!isdigit((unsigned char)e->d_name[0]))
      continue;
    Process p = {.pid = atoi(e->d_name)};
    char path[320], line[256];
    snprintf(path, sizeof path, "/proc/%d/status", p.pid);
    FILE *f = fopen(path, "r");
    if (!f)
      continue;
    while (fgets(line, sizeof line, f)) {
      if (sscanf(line, "Name: %127[^\n]", p.name) == 1)
        continue;
      if (sscanf(line, "VmRSS: %llu", &p.rss) == 1)
        break;
    }
    fclose(f);
    if (!p.name[0] || (filter && !fuzzy(p.name, filter)))
      continue;
    size_t i = 0;
    while (i < n && top[i].rss >= p.rss)
      i++;
    if (i >= 10)
      continue;
    if (n < 10)
      n++;
    memmove(top + i + 1, top + i, (n - i - 1) * sizeof p);
    top[i] = p;
  }
  closedir(dir);
  puts(
      "\nPROCESSOS · até 10 por memória residente\n     PID    RSS MiB   Nome");
  for (size_t i = 0; i < n && i < rows; i++) {
    printf("%8d %10.1f   ", top[i].pid, top[i].rss / 1024.);
    safe(top[i].name);
    puts("");
  }
  return 0;
}
int security(void) {
  const char *paths[] = {"/sys/fs/selinux/enforce",
                         "/sys/module/apparmor/parameters/enabled",
                         "/proc/sys/kernel/randomize_va_space",
                         "/proc/sys/kernel/yama/ptrace_scope",
                         "/proc/sys/fs/protected_symlinks",
                         "/proc/sys/fs/protected_hardlinks"};
  const char *names[] = {
      "SELinux (1 enforcing)",    "AppArmor (Y ativo)",
      "ASLR (2 completo)",        "Yama (0 a 3)",
      "Proteção de symlinks (1)", "Proteção de hardlinks (1)"};
  for (size_t i = 0; i < sizeof paths / sizeof *paths; i++) {
    FILE *f = fopen(paths[i], "r");
    char line[32];
    printf("%-32s ", names[i]);
    if (f && fgets(line, sizeof line, f)) {
      line[strcspn(line, "\n")] = 0;
      safe(line);
      puts("");
    } else
      puts("indisponível");
    if (f)
      fclose(f);
  }
  puts("Escopo local. Ausência de leitura não indica proteção desativada.");
  return 0;
}

FILE *regular(const char *path) {
  int fd = open(path, O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC);
  if (fd < 0)
    return NULL;
  struct stat st;
  if (fstat(fd, &st) || !S_ISREG(st.st_mode)) {
    close(fd);
    return NULL;
  }
  FILE *f = fdopen(fd, "r");
  if (!f)
    close(fd);
  return f;
}
int logs(const char *path) {
  FILE *f = regular(path);
  if (!f) {
    fputs("Não foi possível ler o arquivo regular\n", stderr);
    return 1;
  }
  char *line = NULL;
  size_t cap = 0;
  u64 failed = 0, ok = 0, ban = 0;
  while (getline(&line, &cap, f) >= 0) {
    if (strstr(line, "Failed password") ||
        strstr(line, "authentication failure"))
      failed++;
    if (strstr(line, "Accepted password") || strstr(line, "Accepted publickey"))
      ok++;
    if (strstr(line, " Ban "))
      ban++;
  }
  int error = ferror(f);
  free(line);
  fclose(f);
  printf("Linhas com falhas: %llu | aceites: %llu | bloqueios: %llu\n", failed,
         ok, ban);
  return error ? 1 : 0;
}
static const char *needle;
static bool filenames;
static int skipped;
static int visit(const char *path, const struct stat *st, int type,
                 struct FTW *info) {
  if (type == FTW_DNR || type == FTW_NS) {
    skipped++;
    return 0;
  }
  if (type != FTW_F || !S_ISREG(st->st_mode))
    return 0;
  if (filenames) {
    if (fuzzy(path + info->base, needle)) {
      safe(path);
      puts("");
    }
    return 0;
  }
  FILE *f = regular(path);
  if (!f) {
    skipped++;
    return 0;
  }
  char line[4096];
  size_t n = 0;
  while (fgets(line, sizeof line, f)) {
    n++;
    if (!strchr(line, '\n') && !feof(f)) {
      int c;
      while ((c = fgetc(f)) != '\n' && c != EOF) {
      }
      skipped++;
      continue;
    }
    if (strstr(line, needle)) {
      line[strcspn(line, "\r\n")] = 0;
      safe(path);
      printf(":%zu: ", n);
      safe(line);
      puts("");
    }
  }
  if (ferror(f))
    skipped++;
  fclose(f);
  return 0;
}
int search(const char *term, const char *dir, bool names) {
  needle = term;
  filenames = names;
  if (nftw(dir, visit, 16, FTW_PHYS | FTW_MOUNT)) {
    perror("busca");
    return 1;
  }
  if (skipped)
    fprintf(stderr, "Entradas ou linhas ignoradas: %d\n", skipped);
  return skipped ? 1 : 0;
}
