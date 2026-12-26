#pragma once
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
typedef unsigned long long u64;
int monitor(bool live, int count, int interval);
int tasks(const char *filter, size_t rows);
int security(void);
int search(const char *term, const char *dir, bool names);
int pcap_summary(const char *path);
FILE *regular(const char *path);
int logs(const char *path);
void safe(const char *text);
