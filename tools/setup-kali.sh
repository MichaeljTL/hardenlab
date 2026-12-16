#!/usr/bin/env bash
# Prepara el entorno Kali de HardenLab (issue #1).
# Es el único entorno en el que se construyen los binarios publicados (C5).
# Las versiones de referencia están en docs/ENTORNO.md; `make doctor` las verifica.
#
# Uso: sudo tools/setup-kali.sh
set -euo pipefail

# Paquetes de compilación, de build por niveles y de análisis (roles 2 a 5).
readonly PAQUETES=(
    gcc clang make pkg-config libsodium-dev python3   # compilación (C1, C5)
    upx-ucl checksec                                  # niveles L2 a L5 y BUILD-INFO.txt
    ghidra radare2                                    # análisis avanzado (#16)
    gdb gef strace ltrace                             # análisis dinámico (#17)
    binutils file binwalk                             # análisis estático (#15)
    pandoc weasyprint                                 # informe (#20): HTML y PDF
)

if [[ "$(id -u)" -ne 0 ]]; then
    echo "Este script instala paquetes: ejecútalo con sudo." >&2
    exit 1
fi

if ! grep -q '^ID=kali' /etc/os-release; then
    echo "Aviso: no es Kali. Los binarios publicados solo se construyen en Kali (C5)." >&2
fi

export DEBIAN_FRONTEND=noninteractive
apt-get update
apt-get install -y --no-install-recommends "${PAQUETES[@]}"

# El paquete gef instala el comando `gef` (gdb con GEF cargado); no hace falta tocar ~/.gdbinit.
echo "Listo. Verifica las versiones con: make doctor"
