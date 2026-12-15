#!/bin/sh
# Copia cada nivel a dist/ con una etiqueta aleatoria (contrato C5).
# Uso: tools/dist.sh <mapa> <dir-dist> <nivel>...   (por ejemplo: build/dist-map.txt dist L0 L1 L2)
#
# L0–L3 reciben letras de A–D y L4–L5 de E–F, para que bin-v1 (A–D) no cambie al agregar bin-v2.
# El mapa se conserva entre ejecuciones: un nivel que ya tiene letra la mantiene, y solo los
# niveles nuevos sortean entre las letras libres de su grupo.
set -eu

if [ $# -lt 3 ]; then
    echo "uso: $0 <mapa> <dir-dist> <nivel>..." >&2
    exit 2
fi
MAP=$1
DIST=$2
shift 2

mkdir -p "$(dirname "$MAP")"
touch "$MAP"

# letras_del_grupo <nivel>: letras que le corresponden al grupo del nivel.
letras_del_grupo() {
    case "$1" in
        L0|L1|L2|L3) echo "A B C D" ;;
        L4|L5)       echo "E F" ;;
        *) echo "dist: nivel desconocido: $1" >&2; exit 2 ;;
    esac
}

for nivel in "$@"; do
    [ -x "build/$nivel/secvault" ] || { echo "dist: falta build/$nivel/secvault" >&2; exit 2; }
    grep -q " $nivel\$" "$MAP" && continue
    libres=$(for l in $(letras_del_grupo "$nivel"); do
                 grep -q "^$l " "$MAP" || echo "$l"
             done)
    [ -n "$libres" ] || { echo "dist: no quedan letras para $nivel" >&2; exit 2; }
    echo "$(echo "$libres" | shuf -n 1) $nivel" >> "$MAP"
done

rm -rf "$DIST"
mkdir -p "$DIST"
for nivel in "$@"; do
    letra=$(grep " $nivel\$" "$MAP" | cut -d ' ' -f 1)
    cp "build/$nivel/secvault" "$DIST/secvault-$letra"
done
sort -o "$MAP" "$MAP"
(cd "$DIST" && sha256sum secvault-* > SHA256SUMS)
echo "dist: $# binarios en $DIST/, correspondencia en $MAP"
