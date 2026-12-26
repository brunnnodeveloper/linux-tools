# linux-tools

**Um laboratório do kernel Linux no terminal.** Com o comando `lt`, você mede a atividade do sistema, compara contadores de rede, lê capturas offline e investiga eventos de autenticação. Cada exercício liga uma observação a uma interface do kernel.

O programa roda em espaço de usuário. Consulte os dados que sua conta já pode ler. Nenhum módulo precisa ser carregado e os comandos de diagnóstico não alteram políticas do sistema.

## Primeira execução

Use Linux com procfs, GCC, GNU Make e Rust estável recente (rustc 1.70+). Python 3 é usado nos testes. O tmux é opcional. Em Debian 13, os pacotes são `build-essential rustc python3 tmux`.

```sh
git clone https://github.com/brunnnodeveloper/linux-tools.git
cd linux-tools
make
make test
./lt sistema
./lt painel 0 1000
```

No painel contínuo, digite uma letra e pressione **Enter**. Use **r** para rede, **p** para painel, **s** para abrir ou fechar a visão de segurança e **q** para sair. Em um terminal pequeno, o painel reduz o número de processos exibidos. Use `./lt processos` para consultar a lista separadamente.

### Exemplo de leitura

```text
LINUX TOOLS   |   PAINEL
CPU  2.0% ocupada
RAM  1689.6 / 18007.9 MiB em uso (estimativa)
Carga  1 min 0.32   5 min 0.17   15 min 0.35
VM   pgpgin 0.0 KiB/s   pgpgout 0.0 KiB/s

REDE · 0.200 s     RX KiB/s    TX KiB/s    descartes RX/TX no intervalo
lo                     2.26        2.26    0/0
eth0                   0.00        0.00    0/0
```

## Comandos

| Experimento | Comando | Fonte |
|---|---|---|
| Kernel, arquitetura e chamada de sistema | `./lt sistema` | uname, getpid, statvfs |
| Coletar cinco amostras a cada 500 ms | `./lt painel 5 500` | /proc/stat, meminfo, loadavg, vmstat |
| Processos com maior memória residente | `./lt processos` | /proc/PID/status |
| Filtrar nomes por letras em ordem | `./lt processos bsh` | Nome curto do processo |
| Tráfego por interface e descartes | `./lt rede 3 1000` | /proc/net/dev |
| Consultar totais de sockets | `./lt sockets` | /proc/net/sockstat |
| Classificar quadros Ethernet | `./lt pcap build/demo.pcap` | Arquivo gerado abaixo |
| Conferir indicadores de proteção | `./lt seguranca` | sysfs e /proc/sys |
| Contar linhas de autenticação | `./lt logs exemplos/acesso.log` | Registro fictício |
| Buscar texto literal em arquivos | `./lt buscar MemAvailable src` | Árvore local |
| Encontrar nomes por subsequência | `./lt achar mtr src` | Rust via ABI C |
| Abrir painel e shell na mesma sessão | `./lt sessao` | tmux |

Sem parâmetros, painel e rede coletam uma amostra de um segundo. Zero amostras ativa repetição contínua. O intervalo permitido é de 100 a 60000 ms. A saída pode ser redirecionada para um arquivo. Os códigos de saída são 0 para execução concluída, 1 para erro ou busca parcial e 2 para uso inválido.

## Laboratório guiado

### 1. O que o kernel conta como trabalho?

```sh
head -1 /proc/stat
./lt painel 3 1000
head -1 /proc/stat
```

Em [monitor.c](src/monitor.c), a CPU ocupada é calculada pela diferença de user, nice, system, irq, softirq e steal dividida pela diferença total, incluindo idle e iowait. Guest já integra outros campos. Steal representa tempo tomado pelo hipervisor. Se os contadores recuarem, o painel descarta o intervalo.

Compare com a carga média. Ela inclui tarefas executáveis e tarefas em espera ininterruptível, portanto pode subir mesmo com CPU livre. A estimativa de RAM usa MemTotal menos MemAvailable. RSS pode incluir páginas compartilhadas. Somar os RSS pode contar páginas duas vezes. Em contêineres, o procfs pode representar o hospedeiro e não os limites do cgroup.

### 2. Por que a taxa muda entre leituras?

Compare `./lt rede 5 200` com `./lt rede 1 1000`. Cada taxa usa a diferença de bytes dividida por 1024 e pelos segundos medidos com CLOCK_MONOTONIC. Uma rajada curta fica menos visível em uma janela longa. São consideradas até 128 interfaces. O contador é por interface, sem atribuição de banda a um PID.

### 3. O que cabe em 14 bytes?

```sh
python3 exemplos/captura.py > build/demo.pcap
./lt pcap build/demo.pcap
python3 exemplos/captura.py --big > build/invertido.pcap
./lt pcap build/invertido.pcap
```

Os dois arquivos devem produzir três quadros, 42 bytes capturados e um cabeçalho de cada tipo, IPv4, IPv6 e ARP. Os últimos dois bytes do cabeçalho Ethernet identificam o protocolo. A ordem dos bytes do arquivo muda, mas a do EtherType permanece a mesma. Confira [pcap.c](src/pcap.c). A leitura aceita PCAP clássico 2.4 Ethernet e não decodifica PCAPNG, VLAN interna ou conteúdo das mensagens.

### 4. O que um registro permite concluir?

```sh
./lt logs exemplos/acesso.log
./lt buscar 'Failed password' exemplos
./lt seguranca
```

O exemplo produz duas linhas de falha, uma de aceite e uma de bloqueio. A contagem procura expressões literais e não deduplica eventos. O comando não bloqueia endereços. SELinux, AppArmor, ASLR, Yama e proteção de links são leituras pontuais. Um parâmetro indisponível pode indicar restrição do contêiner. O estado global do AppArmor não informa qual perfil protege um processo.

### 5. Como as linguagens se comunicam?

```sh
./lt achar mtr src
./lt buscar kernel_pid src
objdump -d --disassemble=kernel_pid ./lt
```

[C](src/main.c) coordena o programa. Em Linux x86-64, [Assembly](src/pid.S) solicita getpid ao kernel e C compara o resultado com a libc. Outras arquiteturas usam getpid da libc. Para testar esse caminho, execute `make clean && make test ASM=`. A rotina [Rust](src/busca.rs) recebe strings terminadas em NUL e compara bytes em sequência, ignorando diferenças entre maiúsculas e minúsculas ASCII. Não requer Cargo nem pacotes externos.

Use a busca em pastas de texto confiáveis. A travessia evita links simbólicos e outros sistemas de arquivos. Linhas grandes demais para o buffer de 4096 bytes são ignoradas e sinalizadas. A busca literal diferencia maiúsculas de minúsculas.

## Referências e escopo

| Leitura | Aplicação nesta versão |
|---|---|
| [Artes do Sul](https://artesdosul.com/tools/22-melhores-ferramentas-terminal-linux/) | Painel inspirado em btop e htop, busca por conteúdo e subsequência inspirada em ripgrep e fzf |
| [Linux Descomplicado](https://www.linuxdescomplicado.com.br/2015/09/30-ferramentas-que-todo-sysadmin-linux-deve-conhecer.html) | Espaço disponível, memória virtual, sockets e registros |
| [Smarter Execution](https://smarterexecution.pt/ferramentas-essenciais-para-administradores-linux/) | Sessões tmux, leitura de eventos de autenticação e exercícios de rede |
| [TuxCare](https://tuxcare.com/pt-br/blog/linux-security-tools/) | Controles de acesso e análise defensiva de capturas |

Os artigos incluem ferramentas especializadas com funções além deste laboratório. Esta versão não realiza varredura de dispositivos, captura ao vivo, rastreamento de rotas, gestão de patches, backup, detecção de malware ou alterações de firewall.

Consulte também a [documentação do procfs](https://docs.kernel.org/filesystems/proc.html) e as [estatísticas de rede do Linux](https://docs.kernel.org/networking/statistics.html).

[Licença MIT](LICENSE)
