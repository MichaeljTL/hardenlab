#!/bin/sh
# Escribe BUILD-INFO.txt junto a un binario de nivel (contrato C5).
# Uso: tools/build_info.sh <binario> <CFLAGS> <LDFLAGS> <posproceso>
# No se publica hasta la etapa 4: revela los flags del nivel.
set -eu

if [ $# -ne 4 ] || [ ! -f "$1" ]; then
    echo "uso: $0 <binario> <CFLAGS> <LDFLAGS> <posproceso>" >&2
    exit 2
fi
BIN=$1
OUT=$(dirname "$BIN")/BUILD-INFO.txt

# Commit del código; "-dirty" si hay cambios sin commit en src/ o en el Makefile.
commit=$(git rev-parse --short HEAD 2>/dev/null || echo desconocido)
if ! git diff --quiet HEAD -- src Makefile 2>/dev/null; then
    commit="$commit-dirty"
fi

# checksec puede faltar fuera de Kali (por ejemplo en el CI): se deja constancia en vez de fallar.
if command -v checksec >/dev/null 2>&1; then
    sec=$(checksec --file="$BIN" 2>&1 | sed 's/\x1b\[[0-9;]*m//g')
else
    sec="checksec no disponible en este entorno"
fi

{
    echo "Binario:     $BIN"
    echo "Commit:      $commit"
    echo "Compilador:  $(${CC:-gcc} --version | head -n 1)"
    echo "CFLAGS:      $2"
    echo "LDFLAGS:     $3"
    echo "Posproceso:  $4"
    echo "Tamaño:      $(wc -c < "$BIN" | tr -d ' ') bytes"
    echo "SHA-256:     $(sha256sum "$BIN" | cut -d ' ' -f 1)"
    echo
    echo "checksec:"
    echo "$sec"
} > "$OUT"
