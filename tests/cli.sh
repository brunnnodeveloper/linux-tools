#!/bin/sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
./lt sistema > "$tmp/out"
grep -q PID "$tmp/out"
./lt painel 2 100 > "$tmp/out"
test "$(grep -c '^CPU ' "$tmp/out")" = 2
grep -q 'RAM ' "$tmp/out"
grep -q 'DISCO /' "$tmp/out"
./lt rede 1 100 | grep -q 'RX KiB'
cp ./lt "$tmp/ltquasar"
"$tmp/ltquasar" processos ltquasar | grep -q " ltquasar$"
./lt seguranca | grep -q SELinux
./lt logs exemplos/acesso.log | grep -q 'falhas: 2 | aceites: 1 | bloqueios: 1'
./lt achar mtr src | grep -q monitor.c
./lt buscar 'Failed password' exemplos > "$tmp/out"
test "$(wc -l < "$tmp/out")" = 2
for flag in --big --little; do
  python3 exemplos/captura.py "$flag" > "$tmp/demo"
  ./lt pcap "$tmp/demo" > "$tmp/out"
  grep -q 'Quadros: 3 | bytes capturados: 42' "$tmp/out"
  grep -q 'IPv4: 1 | IPv6: 1 | ARP: 1' "$tmp/out"
done
expect_error(){
  want=$1; shift
  status=0
  ./lt "$@" >/dev/null 2>&1 || status=$?
  test "$status" = "$want"
}
head -c 49 "$tmp/demo" > "$tmp/bad"
expect_error 1 pcap "$tmp/bad"
expect_error 1 pcap exemplos/acesso.log
expect_error 2 painel -1
expect_error 2 rede 1 0
expect_error 2 desconhecido
ln -s "$tmp/demo" "$tmp/link"
expect_error 1 logs "$tmp/link"
echo 'Testes da CLI concluídos.'
