---
label: E
tool: strace
tool_version: 7.3
config: -f -e trace=openat
analyst: MichaeljTL
release: bin-v2
binary_sha256: fdd9156ac83853c6f453d6fda23be126fd2f1e70ba968b9e1b6e5b8ffe945a00
order: 5
time_min: 20
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: estático (no carga `.so`).
Evidencia: la traza no muestra `openat` de bibliotecas.

## T2
Afirmación: estático.
Evidencia: misma de T1.

## T3
Afirmación: na.
Evidencia: —

## T4
Afirmación: **se observa la lectura de `/proc/self/status`** (no una ruta de usuario): es la fuente del
anti-debug.
Evidencia: ver T12.

## T5
Afirmación: na.
Evidencia: —

## T6
Afirmación: na.
Evidencia: —

## T7
Afirmación: na.
Evidencia: —

## T8
Afirmación: na — sale por el anti-debug antes de operar sobre el vault.
Evidencia: T12.

## T9
Afirmación: na.
Evidencia: —

## T10
Afirmación: na.
Evidencia: —

## T11
Afirmación: na — el flujo se corta por el anti-debug.
Evidencia: T12.

## T12
Afirmación: **anti-debug detectado por strace**. Bajo strace (que usa `ptrace`), E abre
`/proc/self/status`, detecta `TracerPid != 0` y termina con **código 10 (TAMPER)**. Corrida normal
(sin trazador): `exit=0`. Es la firma del anti-debug por `TracerPid`.
Evidencia:
```
$ strace -e trace=openat ./secvault-E --password-stdin list /tmp/ve.svlt
openat(AT_FDCWD, "/proc/self/status", O_RDONLY) = 3
+++ exited with 10 +++
$ strace -f -o /dev/null ./secvault-E ... ; echo $?     # => 10
# normal (sin strace): exit=0
```
Neutralización reproducible: ver `analysis/E/gdb.md` T12 (redirección de `/proc/self/status`).
