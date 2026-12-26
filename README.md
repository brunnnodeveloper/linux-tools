# linux-tools

[![Linux terminal showing CPU utilization, estimated memory use, load, paging, network rates and free disk space](docs/media/preview.png)](https://brunnnodeveloper.github.io/linux-tools/)

**A Linux systems lab in one command-line tool.** Read kernel counters, measure how they change, and check your interpretation against small, reproducible examples. The program runs in user space without root privileges or a kernel module.

[**Explore the interactive lab**](https://brunnnodeveloper.github.io/linux-tools/) · [**Watch the 2× tour**](https://brunnnodeveloper.github.io/linux-tools/#tour) · [**Command reference**](#command-reference)

## Build and run

Use Linux with procfs, GCC, GNU Make and Rust 1.70 or later. Python 3 runs the capture generator used by the tests. Install tmux if you want a split terminal. On Debian 13 the packages are `build-essential rustc python3 tmux`. No Cargo packages are required.

```sh
git clone https://github.com/brunnnodeveloper/linux-tools.git
cd linux-tools
make
make test
./lt system
./lt dashboard 0 1000
```

In continuous mode, type a letter and press **Enter**. Use **r** for interface rates, **p** for the full panel, **s** to toggle security settings and **q** to exit. The panel fits the process list to the terminal height. Run `./lt processes` separately on a small display.

## Terminal walkthroughs

Select a GIF to open its interactive chapter. Step through the commands, copy them, and compare the recorded output with your own results. The animations replay selected CLI output with simulated typing. The browser has no access to your machine's kernel counters.

### 01 · CPU time and memory

[![Terminal replay of system information, dashboard sampling and process filtering](docs/media/system.gif)](https://brunnnodeveloper.github.io/linux-tools/#system)

**Why can load rise while CPU usage stays low?** Linux load includes tasks in uninterruptible sleep. A task waiting on I/O can contribute to load without occupying a CPU.

```sh
head -1 /proc/stat
./lt dashboard 3 1000
head -1 /proc/stat
```

[monitor.c](src/monitor.c) adds user, nice, system, IRQ, soft IRQ and steal ticks. It divides the change in this sum by the total change including idle and I/O wait. Guest ticks already contribute to other fields. Steal represents time taken by the hypervisor. The monitor rejects decreasing aggregate counters.

Memory use is estimated as MemTotal minus MemAvailable. Summing process RSS can count shared pages more than once. A container may expose host totals through procfs even when a cgroup limits its resources.

### 02 · Network rates and Ethernet headers

[![Terminal replay showing interface rates, socket counts and an offline Ethernet capture](docs/media/network.gif)](https://brunnnodeveloper.github.io/linux-tools/#network)

Compare `./lt network 5 200` with `./lt network 1 1000`. The rate is the change in bytes divided by elapsed monotonic seconds and 1,024. A brief burst looks smaller in a longer window. [Change the interval in the rate calculator](https://brunnnodeveloper.github.io/linux-tools/#rates).

```sh
python3 exemplos/captura.py > build/demo.pcap
./lt pcap build/demo.pcap
python3 exemplos/captura.py --big > build/big.pcap
./lt pcap build/big.pcap
```

Expect **3 frames and 42 captured bytes** in both files. The [fixture generator](exemplos/captura.py) writes three 14-byte headers, one each for IPv4, IPv6 and ARP. The file byte order changes while the Ethernet type field stays in network byte order. [pcap.c](src/pcap.c) accepts classic Ethernet PCAP 2.4. It skips payloads and does not decode PCAPNG or inner VLAN protocols.

### 03 · Security controls, logs and search

[![Terminal replay of kernel protection settings, sample authentication logs and Rust filename matching](docs/media/inspection.gif)](https://brunnnodeveloper.github.io/linux-tools/#inspection)

```sh
./lt security
./lt logs exemplos/acesso.log
./lt grep 'Failed password' exemplos
./lt find mtr src
```

The [sample log](exemplos/acesso.log) contains two failure lines, one successful login and one ban. The tool counts literal matches without deduplicating events or blocking addresses. An unavailable security control may be hidden by the environment. A global AppArmor flag cannot tell you which profile protects a particular process.

The search term `mtr` matches **m**oni**t**o**r**.c because the letters occur in order. The [Rust matcher](src/busca.rs) receives NUL-terminated byte strings over the C ABI and ignores ASCII case. Literal content search is case-sensitive. Use trusted text directories. The walker skips symlinks and mount boundaries and reports lines that exceed its 4,096-byte buffer.

## Command reference

| Command | What it reads or starts |
|---|---|
| `./lt system` | Kernel release, architecture, PID, online CPUs and root filesystem capacity |
| `./lt dashboard 5 500` | Five snapshots from procfs and statvfs at 500 ms intervals |
| `./lt processes [filter]` | Up to ten processes by RSS using /proc/PID/status |
| `./lt network 3 1000` | RX, TX and drops on up to 128 interfaces from /proc/net/dev |
| `./lt sockets` | Local socket counters from /proc/net/sockstat |
| `./lt pcap FILE` | Ethernet frame counts from a regular file |
| `./lt security` | SELinux, AppArmor, ASLR, Yama and link protections |
| `./lt logs FILE` | Authentication and ban markers |
| `./lt grep TEXT DIR` | Recursive literal text search |
| `./lt find TERM DIR` | Filename subsequence matches |
| `./lt session` | A tmux session with the dashboard and a shell |

Dashboard and network default to one sample over 1,000 ms. A count of zero repeats until stopped. Valid intervals range from 100 to 60,000 ms. Exit codes are 0 for success, 1 for an error or incomplete search, and 2 for invalid usage. Earlier Portuguese command names remain available.

## Trace a syscall across the language boundary

On x86-64 Linux, [pid.S](src/pid.S) loads the getpid syscall number into RAX and executes the syscall instruction. [main.c](src/main.c) compares the returned PID with libc. Other architectures use libc directly. Inspect the assembly build before testing the portable path.

```sh
objdump -d --disassemble=kernel_pid ./lt
make clean
make test ASM=
```

The lab focuses on observation. It does not capture live traffic, attribute bandwidth to individual processes, scan remote hosts, change firewall rules or manage patches and backups.

## Further reading

- [Linux procfs documentation](https://docs.kernel.org/filesystems/proc.html) and [network statistics](https://docs.kernel.org/networking/statistics.html)
- [Artes do Sul](https://artesdosul.com/tools/22-melhores-ferramentas-terminal-linux/) — terminal dashboards and search
- [Linux Descomplicado](https://www.linuxdescomplicado.com.br/2015/09/30-ferramentas-que-todo-sysadmin-linux-deve-conhecer.html) — storage, sockets and system logs
- [Smarter Execution](https://smarterexecution.pt/ferramentas-essenciais-para-administradores-linux/) — terminal sessions and Linux administration
- [TuxCare](https://tuxcare.com/pt-br/blog/linux-security-tools/) — defensive controls and packet analysis

[MIT license](LICENSE)
