---
label: E
tool: strings
tool_version: 2.47.50.20261120
config: -a
analyst: MichaeljTL
release: bin-v2
binary_sha256: fdd9156ac83853c6f453d6fda23be126fd2f1e70ba968b9e1b6e5b8ffe945a00
order: 5
time_min: 15
scores: {T1: na, T2: 0, T3: 0, T4: 1, T5: na, T6: na, T7: 0, T8: 1, T9: na, T10: na, T11: na, T12: 1}
misread: []
scorer: MichaeljTL
---

## T1
Afirmación: no se recupera nada relevante con esta herramienta.
Evidencia: —

## T2
Afirmación: no se recupera el nombre de libsodium (estático).
Evidencia: `strings -a secvault-E | grep -c 'libsodium.so'` → `0`.

## T3
Afirmación: **las cadenas de usuario NO aparecen en claro** (cifradas), igual que D. Ni comandos ni
mensajes acentuados.
Evidencia:
```
$ strings -a secvault-E | grep -c 'Licencia Premium activada'      # => 0
$ grep -ac "$(printf 'Las contrase\303\261as no coinciden')" secvault-E   # => 0
```

## T4
Afirmación: parcial. El magic `SVLT` sí aparece (2 veces). Los datos sensibles de usuario no.
Evidencia:
```
$ strings -a secvault-E | grep -c '^SVLT$'      # => 2
```

## T5
Afirmación: no se recupera (stripped).
Evidencia: —

## T6
Afirmación: no se recupera.
Evidencia: —

## T7
Afirmación: no se recupera (nombres de cripto ausentes).
Evidencia: `strings -a secvault-E | grep -icE 'pwhash|xchacha'` → `0`.

## T8
Afirmación: parcial. Solo el magic `SVLT`.
Evidencia: salida de T4.

## T9
Afirmación: no se recupera.
Evidencia: —

## T10
Afirmación: no se recupera con esta herramienta (no ejecuta el binario).
Evidencia: —

## T11
Afirmación: no se recupera.
Evidencia: —

## T12
Afirmación: **detección de protecciones vía cadenas**. Aunque las cadenas de usuario están cifradas,
las de la maquinaria de protección **no** se cifran y quedan visibles: `/proc/self/status` y
`TracerPid:` (anti-debug por TracerPid) y `HRDN-INTEGRITY` (magic del bloque de checksum de
integridad). Indica anti-debug + verificación de integridad. No empaquetado (strings no muestra
stub UPX; ver binwalk).
Evidencia:
```
$ strings -a secvault-E | grep -E 'HRDN-INTEGRITY|/proc/self/status|TracerPid'
HRDN-INTEGRITY
/proc/self/status
TracerPid:
```
