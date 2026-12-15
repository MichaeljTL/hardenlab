#!/usr/bin/env python3
"""Genera build/gen/strings_obf.h a partir de src/strings.def (issue #11, contrato C4, C5).

Cada cadena de usuario se guarda cifrada para que no aparezca en claro en el binario L3.
El esquema y la clave no se documentan aquí ni en los contratos: viven en este generador y en
la rama L3 de src/sv_strings.c, que los analistas no abren hasta cerrar la etapa 3. El ground
truth de la etapa 4 describe el algoritmo.

Uso: tools/obfuscate.py <strings.def> <salida.h>
"""
import os
import re
import secrets
import sys

KEYLEN = 32
# Decodifica los escapes de C que aparecen en strings.def. El archivo es UTF-8: los demás bytes
# (acentos, eñes) se toman tal cual. Un escape no contemplado es un error, no un dato silencioso.
ESCAPES = {"n": b"\n", "t": b"\t", "r": b"\r", "\\": b"\\", '"': b'"', "0": b"\0"}
ENTRY_RE = re.compile(r'^\s*SV_S\(\s*[A-Z0-9_]+\s*,\s*"(.*)"\s*\)\s*$')


def decode_literal(raw: bytes) -> bytes:
    """Convierte el contenido textual de un literal de C (en bytes UTF-8) a sus bytes reales."""
    salida = bytearray()
    i = 0
    while i < len(raw):
        c = raw[i]
        if c != ord("\\"):
            salida.append(c)
            i += 1
            continue
        if i + 1 >= len(raw):
            raise ValueError("barra invertida al final del literal")
        esc = chr(raw[i + 1])
        if esc not in ESCAPES:
            raise ValueError(f"escape no soportado: \\{esc}")
        salida += ESCAPES[esc]
        i += 2
    return bytes(salida)


def parse_def(ruta: str) -> list[bytes]:
    """Lee strings.def en orden y devuelve los bytes reales de cada cadena (= orden del enum)."""
    cadenas = []
    with open(ruta, "rb") as f:
        for linea in f:
            m = ENTRY_RE.match(linea.decode("utf-8").rstrip("\n"))
            if m:
                cadenas.append(decode_literal(m.group(1).encode("utf-8")))
    if not cadenas:
        raise SystemExit(f"obfuscate: no se encontró ninguna SV_S(...) en {ruta}")
    return cadenas


def cifrar(cadenas: list[bytes], clave: bytes) -> list[bytes]:
    """XOR de cada byte con la clave, desfasada por índice de cadena para que iguales difieran."""
    cifradas = []
    for idx, s in enumerate(cadenas):
        inicio = (idx * 17) % KEYLEN
        cifradas.append(bytes(b ^ clave[(inicio + j) % KEYLEN] for j, b in enumerate(s)))
    return cifradas


def fmt_bytes(data: bytes) -> str:
    return ", ".join(f"0x{b:02x}" for b in data)


def emitir(cadenas: list[bytes], clave: bytes, salida: str) -> None:
    cifradas = cifrar(cadenas, clave)
    os.makedirs(os.path.dirname(salida) or ".", exist_ok=True)
    with open(salida, "w", encoding="utf-8", newline="\n") as f:
        f.write("/* Generado por tools/obfuscate.py desde src/strings.def. NO EDITAR. */\n")
        f.write("#ifndef SV_STRINGS_OBF_H\n#define SV_STRINGS_OBF_H\n\n")
        f.write(f"#define SV_OBF_KEYLEN {KEYLEN}\n\n")
        f.write(f"static const unsigned char sv_obf_key[SV_OBF_KEYLEN] = {{ {fmt_bytes(clave)} }};\n\n")
        for idx, c in enumerate(cifradas):
            cuerpo = fmt_bytes(c) if c else ""
            f.write(f"static const unsigned char sv_obf_d{idx}[] = {{ {cuerpo} }};\n")
        f.write("\nstatic const struct { const unsigned char *data; unsigned len; }\n")
        f.write("sv_obf_table[] = {\n")
        for idx, s in enumerate(cadenas):
            f.write(f"    {{ sv_obf_d{idx}, {len(s)}u }},\n")
        f.write("};\n\n#endif /* SV_STRINGS_OBF_H */\n")


def main() -> None:
    if len(sys.argv) != 3:
        raise SystemExit(f"uso: {sys.argv[0]} <strings.def> <salida.h>")
    cadenas = parse_def(sys.argv[1])
    clave = secrets.token_bytes(KEYLEN)
    emitir(cadenas, clave, sys.argv[2])
    print(f"obfuscate: {len(cadenas)} cadenas cifradas en {sys.argv[2]}")


if __name__ == "__main__":
    main()
