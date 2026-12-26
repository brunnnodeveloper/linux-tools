#include "lt.h"
#include <stdint.h>

// PCAP clássico 2.4. Só os primeiros 14 bytes de cada quadro são interpretados.
static uint32_t word(const uint8_t *b, bool le) {
  uint32_t n = 0;
  for (int i = 0; i < 4; i++)
    n = (n << 8) | b[le ? 3 - i : i];
  return n;
}
int pcap_summary(const char *path) {
  FILE *f = regular(path);
  if (!f) {
    fputs("PCAP ilegível\n", stderr);
    return 1;
  }
  uint8_t buf[8192];
  u64 frames = 0, bytes = 0, ipv4 = 0, ipv6 = 0, arp = 0, other = 0;
  if (fread(buf, 1, 24, f) != 24)
    goto invalid;
  uint32_t magic = word(buf, false);
  bool le = magic == 0xd4c3b2a1 || magic == 0x4d3cb2a1;
  if (!le && magic != 0xa1b2c3d4 && magic != 0xa1b23c4d)
    goto invalid;
  uint32_t snap = word(buf + 16, le);
  if (!snap || word(buf + 20, le) != 1 ||
      word(buf + 4, le) != (le ? 0x40002u : 0x20004u))
    goto invalid;
  for (;;) {
    size_t n = fread(buf, 1, 16, f);
    if (!n && feof(f) && !ferror(f))
      break;
    if (n != 16)
      goto invalid;
    uint32_t left = word(buf + 8, le);
    if (left > snap || left > word(buf + 12, le))
      goto invalid;
    frames++;
    bytes += left;
    if (left >= 14) {
      if (fread(buf, 1, 14, f) != 14)
        goto invalid;
      left -= 14;
      switch (buf[12] * 256 + buf[13]) {
      case 0x800:
        ipv4++;
        break;
      case 0x86dd:
        ipv6++;
        break;
      case 0x806:
        arp++;
        break;
      default:
        other++;
      }
    } else
      other++;
    while (left) {
      size_t len = left < sizeof buf ? left : sizeof buf;
      if (fread(buf, 1, len, f) != len)
        goto invalid;
      left -= len;
    }
  }
  fclose(f);
  printf("Quadros: %llu | bytes capturados: %llu\nIPv4: %llu | IPv6: %llu | "
         "ARP: %llu | outros/curtos: %llu\n",
         frames, bytes, ipv4, ipv6, arp, other);
  return 0;
invalid:
  fclose(f);
  fputs("Captura truncada ou incompatível. Use PCAP clássico 2.4 Ethernet.\n",
        stderr);
  return 1;
}
