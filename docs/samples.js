const samples = [
  {
    "cmd": "./lt system",
    "lines": [
      "Linux 6.18.64 · x86_64 · PID 16414 · online CPUs 5",
      "/  28.51 GiB available of 31.45 GiB"
    ],
    "caption": "Identify the running kernel and the process making the system call."
  },
  {
    "cmd": "./lt dashboard 1 500",
    "lines": [
      "LINUX TOOLS   |   DASHBOARD",
      "CPU  3.5% busy",
      "RAM  2064.0 / 18007.9 MiB used (estimate)",
      "Load  1 min 0.24   5 min 0.18   15 min 0.27",
      "VM   pgpgin 0.0 KiB/s   pgpgout 0.0 KiB/s",
      "",
      "NET · 0.501 s     RX KiB/s    TX KiB/s    drops RX/TX",
      "lo                     0.90        0.90    0/0",
      "eth0                   0.00        0.00    0/0",
      "eth1                   0.00        0.00    0/0",
      "",
      "DISK /   28.51 GiB available"
    ],
    "caption": "CPU time comes from two readings of /proc/stat, half a second apart."
  },
  {
    "cmd": "./lt processes bash",
    "lines": [
      "PROCESSES · top resident memory",
      "     PID    RSS MiB   Name",
      "   16408        1.9   bash",
      "    5287        1.8   bash",
      "    4164        1.8   bash",
      "   15014        0.0   bash",
      "   15145        0.0   bash"
    ],
    "caption": "Each row shows resident memory. Shared pages can appear more than once."
  },
  {
    "cmd": "./lt network 1 500",
    "lines": [
      "LINUX TOOLS   |   INTERFACES",
      "",
      "NET · 0.500 s     RX KiB/s    TX KiB/s    drops RX/TX",
      "lo                     0.00        0.00    0/0",
      "eth0                   0.00        0.00    0/0",
      "eth1                   0.00        0.00    0/0"
    ],
    "caption": "Divide the change in bytes by elapsed seconds and 1,024 to get KiB/s."
  },
  {
    "cmd": "./lt sockets",
    "lines": [
      "sockets: used 308",
      "TCP: inuse 42 orphan 0 tw 0 alloc 43 mem 236",
      "UDP: inuse 0 mem 512",
      "UDPLITE: inuse 0",
      "RAW: inuse 0",
      "FRAG: inuse 0 memory 0"
    ],
    "caption": "Socket counts describe the local network namespace."
  },
  {
    "cmd": "./lt pcap build/demo.pcap",
    "lines": [
      "Frames: 3 | captured bytes: 42",
      "IPv4: 1 | IPv6: 1 | ARP: 1 | other/short: 0"
    ],
    "caption": "Three 14-byte Ethernet headers yield 42 captured bytes."
  },
  {
    "cmd": "./lt security",
    "lines": [
      "SELinux (1 enforcing)            unavailable",
      "AppArmor (Y enabled)             unavailable",
      "ASLR (2 full)                    2",
      "Yama (0 to 3)                    unavailable",
      "Protected symlinks (1)           0",
      "Protected hardlinks (1)          0",
      "An unavailable setting may be hidden by the environment."
    ],
    "caption": "An unavailable control may be hidden by the container."
  },
  {
    "cmd": "./lt logs exemplos/acesso.log",
    "lines": [
      "Failure lines: 2 | accepted: 1 | bans: 1"
    ],
    "caption": "Count matching lines in the sample log. Two failures appear here."
  },
  {
    "cmd": "./lt find mtr src",
    "lines": [
      "src/monitor.c"
    ],
    "caption": "Rust matches m, t and r in order inside the filename monitor.c."
  }
];
