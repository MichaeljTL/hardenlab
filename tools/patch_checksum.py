#!/usr/bin/env python3
"""Rellena el bloque de integridad de un binario L4+ ya enlazado y stripeado (issue #12, C5).

Orden de etapas (C5): compilar -> strip -> patch_checksum.py -> (solo L5) upx.

Localiza la sección .text por sus cabeceras (strip -s las conserva), suma sus bytes y escribe la
dirección, el tamaño y la suma esperada en el bloque que src/harden.c marca con un 'magic' de 16
bytes. El bloque vive en .data, fuera de .text, así que parchearlo no cambia la suma.

Uso: tools/patch_checksum.py <binario>
"""
import struct
import sys

MAGIC = b"HRDN-INTEGRITY\x00\x01"
MASK = (1 << 64) - 1


def leer_seccion_text(data: bytes) -> tuple[int, int, int]:
    """Devuelve (sh_addr, sh_offset, sh_size) de la sección .text de un ELF64 little-endian."""
    if data[:4] != b"\x7fELF" or data[4] != 2 or data[5] != 1:
        raise SystemExit("patch_checksum: no es un ELF64 little-endian")
    e_shoff = struct.unpack_from("<Q", data, 0x28)[0]
    e_shentsize = struct.unpack_from("<H", data, 0x3A)[0]
    e_shnum = struct.unpack_from("<H", data, 0x3C)[0]
    e_shstrndx = struct.unpack_from("<H", data, 0x3E)[0]

    def cabecera(i: int) -> tuple[int, int, int, int]:
        base = e_shoff + i * e_shentsize
        sh_name = struct.unpack_from("<I", data, base)[0]
        sh_addr = struct.unpack_from("<Q", data, base + 0x10)[0]
        sh_offset = struct.unpack_from("<Q", data, base + 0x18)[0]
        sh_size = struct.unpack_from("<Q", data, base + 0x20)[0]
        return sh_name, sh_addr, sh_offset, sh_size

    # La tabla de nombres de secciones: su offset es el de la cabecera e_shstrndx.
    _, _, str_off, _ = cabecera(e_shstrndx)
    for i in range(e_shnum):
        sh_name, sh_addr, sh_offset, sh_size = cabecera(i)
        fin = data.index(b"\x00", str_off + sh_name)
        if data[str_off + sh_name:fin] == b".text":
            return sh_addr, sh_offset, sh_size
    raise SystemExit("patch_checksum: no se encontró la sección .text")


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit(f"uso: {sys.argv[0]} <binario>")
    ruta = sys.argv[1]
    with open(ruta, "rb") as f:
        data = bytearray(f.read())

    sh_addr, sh_offset, sh_size = leer_seccion_text(data)
    suma = sum(data[sh_offset:sh_offset + sh_size]) & MASK

    pos = data.find(MAGIC)
    if pos == -1:
        raise SystemExit("patch_checksum: no se encontró el bloque de integridad (magic)")
    if data.find(MAGIC, pos + 1) != -1:
        raise SystemExit("patch_checksum: el magic aparece más de una vez")

    campos = pos + len(MAGIC)
    data[campos:campos + 24] = struct.pack("<QQQ", sh_addr, sh_size, suma)

    with open(ruta, "wb") as f:
        f.write(data)
    print(f"patch_checksum: .text addr=0x{sh_addr:x} size={sh_size} suma=0x{suma:x} -> {ruta}")


if __name__ == "__main__":
    main()
