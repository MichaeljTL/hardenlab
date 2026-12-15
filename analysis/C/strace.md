---
label: C
tool: strace
tool_version: 7.3
config: -f -e trace=openat,read,write
analyst: MichaeljTL
release: bin-v1
binary_sha256: cbe9fa39d3e6bfb74d7c32be6b231d00b3b94d7721d16a3749be98f2a60c74e3
order: 3
time_min: 15
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: parcial — ausencia de carga de bibliotecas confirma el enlazado estático (no se cargan
`.so`).
Evidencia: la traza no muestra `openat` de `libsodium.so`/`libc.so`.

## T2
Afirmación: estático: sin carga de bibliotecas en la traza.
Evidencia: misma de T1.

## T3
Afirmación: na.
Evidencia: —

## T4
Afirmación: ruta del archivo de bóveda observada.
Evidencia:
```
$ strace -e openat ./secvault-C --password-stdin list /tmp/vC.svlt
openat(AT_FDCWD, "/tmp/vC.svlt", O_RDONLY|O_CLOEXEC) = 3
```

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
Afirmación: parcial. `read`/`write` sobre el fd del `.svlt`.
Evidencia: `read(3, ...)` sobre el fd del vault.

## T9
Afirmación: na.
Evidencia: —

## T10
Afirmación: na.
Evidencia: —

## T11
Afirmación: parcial. Flujo de syscalls (vault, getrandom, I/O).
Evidencia: traza.

## T12
Afirmación: C **no** tiene anti-debug: `exit=0` bajo strace.
Evidencia:
```
$ strace -f -o /dev/null ./secvault-C --password-stdin list /tmp/vC.svlt; echo $?
0
```
