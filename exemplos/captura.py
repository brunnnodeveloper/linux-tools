"""Gera três cabeçalhos Ethernet sintéticos, sem abrir sockets."""
import struct
import sys

def gerar(saida, ordem="<"):
    saida.write(struct.pack(ordem+"IHHIIII", 0xa1b2c3d4, 2, 4, 0, 0, 65535, 1))
    for segundo, tipo in enumerate((0x0800, 0x86dd, 0x0806)):
        saida.write(struct.pack(ordem+"IIII", segundo, 0, 14, 64))
        saida.write(bytes(12) + struct.pack("!H", tipo))

if __name__ == "__main__":
    gerar(sys.stdout.buffer, ">" if "--big" in sys.argv else "<")
