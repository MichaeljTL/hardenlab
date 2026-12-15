#!/bin/sh
# Pruebas de integración del CLI (contratos C4 y C5).
# Uso: tests/cli_test.sh <secvault> [<keygen>]
# Solo compara el código de salida y stdout, nunca stderr: en L3 los mensajes están cifrados.
# Con <keygen> también prueba la activación con una clave válida.
set -u

if [ $# -lt 1 ] || [ ! -x "$1" ]; then
    echo "uso: $0 <secvault> [<keygen>]" >&2
    exit 2
fi
BIN=$1
KEYGEN=${2:-}
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
TAB=$(printf '\t')
S=--password-stdin
M="maestra\n"            # contraseña maestra de las pruebas, como entrada de stdin
V="$TMP/boveda.svlt"
PASS=0
FAIL=0

# run <stdin> <argumentos...>: deja el stdout en OUT y el código de salida en CODE.
run() {
    input=$1
    shift
    OUT=$(printf '%b' "$input" | "$BIN" "$@" 2>/dev/null)
    CODE=$?
}

fail() {
    FAIL=$((FAIL + 1))
    printf 'FALLA: %s\n' "$1" >&2
}

# expect <descripción> <código> [<stdout exacto>]
expect() {
    if [ "$CODE" -eq "$2" ] && { [ $# -lt 3 ] || [ "$OUT" = "$3" ]; }; then
        PASS=$((PASS + 1))
    else
        fail "$1 (código $CODE, se esperaba $2; stdout: '$OUT')"
    fi
}

# check <descripción> <comando...>: el comando de shell debe terminar bien.
check() {
    desc=$1
    shift
    if "$@"; then PASS=$((PASS + 1)); else fail "$desc"; fi
}

# pw_ok <contraseña> <longitud> [alnum]: longitud exacta y, con alnum, sin símbolos.
pw_ok() {
    [ ${#1} -eq "$2" ] || return 1
    if [ $# -ge 3 ]; then
        case $1 in *[!A-Za-z0-9]*) return 1 ;; esac
    fi
    return 0
}

# obf_check: ofuscación de cadenas de L3 (issue #11, contrato C4). Solo corre sobre el binario L3.
# Para cada cadena de strings.def comprueba que sus ocurrencias en el binario son estrictamente
# menos que en L2: así la copia de usuario desaparece de L3 (grep -a -F) pero sin dar un falso
# verde por las cadenas cortas (init, add, get...) que la libc estática incluye por su cuenta.
# Que aparezca en L2 es la otra mitad del criterio: una cadena con 0 ocurrencias en L2 falla.
obf_check() {
    srcdef=$(dirname "$0")/../src/strings.def
    l2bin=$(dirname "$(dirname "$BIN")")/L2/secvault
    if [ ! -f "$srcdef" ] || [ ! -x "$l2bin" ]; then
        echo "cli_test: falta strings.def o el binario L2, se omite la comprobación de ofuscación" >&2
        return
    fi
    defs="$TMP/defs"
    sed -n 's/^[[:space:]]*SV_S([A-Z0-9_]*,[[:space:]]*"\(.*\)")[[:space:]]*$/\1/p' "$srcdef" > "$defs"
    while IFS= read -r raw; do
        [ -n "$raw" ] || continue
        s=$(printf '%b' "$raw")
        c2=$(grep -zaoF -- "$s" "$l2bin" | tr -cd '\0' | wc -c | tr -d ' ')
        c3=$(grep -zaoF -- "$s" "$BIN"   | tr -cd '\0' | wc -c | tr -d ' ')
        if [ "$c2" -gt "$c3" ]; then
            PASS=$((PASS + 1))
        else
            fail "cadena no ofuscada en L3: '$raw' (L2=$c2, L3=$c3)"
        fi
    done < "$defs"
}

# l4_check: anti-debug y checksum de integridad de L4 (issue #12, contrato C2). Solo sobre L4.
# El binario intacto que termina con 0 ya lo cubren los casos normales de abajo (--version, etc.).
l4_check() {
    if command -v gdb >/dev/null 2>&1; then
        # gdb -batch no propaga el código del inferior; 'quit $_exitcode' lo expone.
        gdb -batch -ex run -ex 'quit $_exitcode' --args "$BIN" --version >/dev/null 2>&1
        [ $? -eq 10 ] && PASS=$((PASS + 1)) || fail "anti-debug: gdb no fue detectado"
    else
        echo "cli_test: gdb no está, se omite el anti-debug con gdb" >&2
    fi
    if command -v strace >/dev/null 2>&1; then
        strace -f "$BIN" --version >/dev/null 2>&1
        [ $? -eq 10 ] && PASS=$((PASS + 1)) || fail "anti-debug: strace no fue detectado"
    else
        echo "cli_test: strace no está, se omite el anti-debug con strace" >&2
    fi
    if command -v readelf >/dev/null 2>&1; then
        info=$(readelf -SW "$BIN" | sed 's/\[ *[0-9]*\]//' | awk '$1==".text"{print $4" "$5}')
        off=$(echo "$info" | awk '{print $1}')
        size=$(echo "$info" | awk '{print $2}')
        tam="$TMP/tampered"
        cp "$BIN" "$tam"
        mid=$(( 0x$off + 0x$size / 2 ))
        orig=$(dd if="$tam" bs=1 skip=$mid count=1 2>/dev/null | od -An -tu1 | tr -d ' ')
        nuevo=$(( orig ^ 0xff ))
        printf "$(printf '\\%03o' "$nuevo")" | dd of="$tam" bs=1 seek="$mid" count=1 conv=notrunc 2>/dev/null
        chmod +x "$tam"
        "$tam" --version >/dev/null 2>&1
        [ $? -eq 10 ] && PASS=$((PASS + 1)) || fail "checksum: no detectó un byte cambiado en .text"
    else
        echo "cli_test: readelf no está, se omite la comprobación de checksum" >&2
    fi
}

# ---------- uso ----------
run "" --version;                  expect "--version" 0 "secvault 1.0"
run "";                            expect "sin argumentos" 1 ""
run "" desconocido;                expect "comando desconocido" 1 ""
run "" --version extra;            expect "--version con argumentos de más" 1 ""
run "$M" init $S "$TMP/x.svlt";    expect "--password-stdin después del comando" 1 ""
run "$M" $S;                       expect "--password-stdin sin comando" 1 ""

# ---------- init ----------
run "$M" $S init "$V";                         expect "init" 0 ""
check "init crea el archivo" test -f "$V"
run "$M" $S init "$V";                         expect "init sobre un archivo existente" 8 ""
run "\n" $S init "$TMP/vacia.svlt";            expect "init con maestra vacía" 1 ""
run "" $S init "$TMP/eof.svlt";                expect "init sin secretos (EOF)" 2 ""
run "$M" $S init;                              expect "init sin archivo" 1 ""
run "$M" $S init "$TMP/a.svlt" extra;          expect "init con argumentos de más" 1 ""
run "$M" $S init "$TMP/no-existe/a.svlt";      expect "init en un directorio inexistente" 2 ""

# ---------- add y get ----------
run "${M}clave1\n" $S add "$V" github ana;     expect "add" 0 ""
run "$M" $S get "$V" github;                   expect "get" 0 "ana${TAB}clave1"
run "${M}clave2\n" $S add "$V" github otra;    expect "add duplicado" 8 ""
run "$M" $S get "$V" gitlab;                   expect "get de un sitio inexistente" 7 ""
run "otra\n" $S get "$V" github;               expect "maestra incorrecta" 4 ""
run "$M" $S get "$V";                          expect "get sin sitio" 1 ""
run "${M}x\n" $S add "$V" "a${TAB}b" u;        expect "sitio con tabulador" 1 ""
run "$M" $S add "$V" sinpass u;                expect "add sin contraseña de entrada (EOF)" 2 ""
run "${M}x\n" $S add "$V" github;              expect "add sin usuario" 1 ""

# ---------- add --gen ----------
run "$M" $S add "$V" gen24 u --gen 24;                 expect "add --gen 24" 0 ""
run "$M" $S get "$V" gen24
check "add --gen 24 guarda 24 caracteres" pw_ok "${OUT#*"$TAB"}" 24
run "$M" $S add "$V" nosym u --no-symbols --gen 30;    expect "add --no-symbols --gen 30" 0 ""
run "$M" $S get "$V" nosym
check "add --gen 30 --no-symbols guarda 30 sin símbolos" pw_ok "${OUT#*"$TAB"}" 30 alnum
run "$M" $S add "$V" corto u --gen 7;                  expect "add --gen 7" 1 ""
run "$M" $S add "$V" s u --gen;                        expect "add --gen sin N" 1 ""
run "$M" $S add "$V" s u --gen abc;                    expect "add --gen abc" 1 ""
run "$M" $S add "$V" s u --gen 20 --gen 20;            expect "add --gen repetido" 1 ""
run "${M}x\n" $S add "$V" s u --no-symbols;            expect "add --no-symbols sin --gen" 1 ""
run "${M}x\n" $S add "$V" s u --otra;                  expect "add con opción desconocida" 1 ""

# ---------- list ----------
run "$M" $S list "$V";                         expect "list" 0
check "list en orden de inserción" \
    test "$(printf '%s\n' "$OUT" | cut -f1,2 | tr '\n' ' ')" = \
         "github${TAB}ana gen24${TAB}u nosym${TAB}u "
check "list: created_at es un entero" \
    test -z "$(printf '%s\n' "$OUT" | cut -f3 | grep -v '^[0-9][0-9]*$')"
run "$M" $S list "$V" extra;                   expect "list con argumentos de más" 1 ""

# ---------- rm ----------
run "$M" $S rm "$V" gen24;                     expect "rm" 0 ""
run "$M" $S get "$V" gen24;                    expect "get después de rm" 7 ""
run "$M" $S rm "$V" gen24;                     expect "rm de un sitio inexistente" 7 ""
run "$M" $S list "$V"
check "rm mantiene el orden" test "$(printf '%s\n' "$OUT" | cut -f1 | tr '\n' ' ')" = "github nosym "

# ---------- gen ----------
run "" gen;                     expect "gen" 0
check "gen da 20 caracteres" pw_ok "$OUT" 20
run "" gen 40 --no-symbols;     expect "gen 40 --no-symbols" 0
check "gen 40 --no-symbols da 40 sin símbolos" pw_ok "$OUT" 40 alnum
run "" gen --no-symbols 12;     expect "gen --no-symbols 12" 0
check "gen --no-symbols 12 da 12 sin símbolos" pw_ok "$OUT" 12 alnum
run "" gen 7;                   expect "gen 7" 1 ""
run "" gen 128;                 expect "gen 128" 1 ""
run "" gen abc;                 expect "gen abc" 1 ""
run "" gen 10 20;               expect "gen con dos longitudes" 1 ""

# ---------- bóveda llena y licencia ----------
F="$TMP/llena.svlt"
run "$M" $S init "$F"
for i in 0 1 2 3 4 5 6 7 8 9; do
    run "${M}clave\n" $S add "$F" "s$i" u
done
run "$M" $S list "$F"
check "caben 10 entradas sin licencia" test "$(printf '%s\n' "$OUT" | wc -l)" -eq 10
run "${M}clave\n" $S add "$F" s10 u;                   expect "add con la bóveda llena" 6 ""
run "$M" $S activate "$F" "aaaa-aaaa-aaaa-aaaa";       expect "activate con clave inválida" 9 ""
run "${M}clave\n" $S add "$F" s10 u;                   expect "sigue llena tras una clave inválida" 6 ""
run "$M" $S activate "$F";                             expect "activate sin clave" 1 ""
if [ -n "$KEYGEN" ]; then
    KEY=$("$KEYGEN")
    run "$M" $S activate "$F" "$KEY";                  expect "activate con clave válida" 0 ""
    run "${M}clave\n" $S add "$F" s10 u;               expect "add 11 con Premium" 0 ""
else
    echo "cli_test: sin keygen, se omite la activación con una clave válida" >&2
fi

# ---------- archivos ----------
run "$M" $S get "$TMP/no-existe.svlt" x;       expect "archivo inexistente" 2 ""
head -c 10 "$V" > "$TMP/corto.svlt"
run "$M" $S get "$TMP/corto.svlt" x;           expect "archivo de 10 bytes" 3 ""
cp "$V" "$TMP/copia.svlt"
printf 'X' | dd of="$TMP/copia.svlt" bs=1 seek=60 conv=notrunc 2>/dev/null
run "$M" $S get "$TMP/copia.svlt" github;      expect "archivo alterado" 4 ""

# ---------- sin memoria: SV_ERR_CRYPTO ----------
# Argon2id necesita 64 MiB. Con el espacio de direcciones limitado a 48 MiB el binario arranca, pero
# la derivación de clave falla. Un binario con ASan no arranca con ese límite: ahí se omite el caso,
# y make test lo cubre al correr este script sobre L0.
CRYPTO_LIMIT_KB=49152
if (ulimit -v $CRYPTO_LIMIT_KB && "$BIN" --version) >/dev/null 2>&1; then
    OUT=$( (ulimit -v $CRYPTO_LIMIT_KB && printf '%b' "$M" | "$BIN" $S init "$TMP/sinmem.svlt") 2>/dev/null)
    CODE=$?
    expect "init sin memoria para Argon2id" 5 ""
    check "init sin memoria no deja el archivo" test ! -e "$TMP/sinmem.svlt"
else
    echo "cli_test: el binario no arranca con ulimit -v, se omite el caso de SV_ERR_CRYPTO" >&2
fi

# SV_ERR_TAMPER (10) solo existe desde L4: sus casos (depurador y .text alterado) llegan con #12.

# Comprobaciones por nivel: ofuscación en L3 (necesita L2 al lado), anti-debug y checksum en L4.
case "$BIN" in
    */L3/secvault) obf_check ;;
    */L4/secvault) l4_check ;;
esac

echo "cli_test: $PASS comprobaciones, $FAIL fallas ($BIN)"
[ "$FAIL" -eq 0 ]
