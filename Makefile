CC ?= cc
RUSTC ?= rustc
CFLAGS ?= -O2 -g
WARN = -std=c11 -D_GNU_SOURCE -Wall -Wextra -Wpedantic -Wformat=2
SOURCES = src/main.c src/monitor.c src/local.c src/pcap.c
ASM = $(if $(filter x86_64%,$(shell $(CC) -dumpmachine)),src/pid.S)
lt: $(SOURCES) src/lt.h $(ASM) build/libbusca.a
	$(CC) $(WARN) $(CFLAGS) $(if $(ASM),-DWITH_ASM) $(SOURCES) $(ASM) build/libbusca.a $(LDFLAGS) -o $@
build/libbusca.a: src/busca.rs
	mkdir -p build
	$(RUSTC) --edition=2021 -O --crate-type staticlib -C panic=abort $< -o $@
test: lt
	$(RUSTC) --edition=2021 --test src/busca.rs -o build/teste
	./build/teste
	sh tests/cli.sh
clean:
	rm -f lt build/libbusca.a build/teste
.PHONY: test clean
