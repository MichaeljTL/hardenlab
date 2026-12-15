---
label: D
tool: strace
tool_version: 7.3
config: -f -e trace=openat,read,write
analyst: MichaeljTL
release: bin-v1
binary_sha256: e52eaf0e3823c73db42738056ff0bc4f43627835ac8db9b7a27d2db4b7045d32
order: 4
time_min: 15
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: parcial — estático (no carga `.so`).
Evidencia: la traza no muestra `openat` de bibliotecas.

## T2
Afirmación: estático.
Evidencia: misma de T1.

## T3
Afirmación: na (strace no vuelca cadenas; pero el programa imprime mensajes en claro al correr, señal
de que descifra en tiempo de ejecución — ver `gdb.md` de D).
Evidencia: —

## T4
Afirmación: ruta del archivo de bóveda observada.
Evidencia:
```
$ strace -e openat ./secvault-D --password-stdin list /tmp/vD.svlt
openat(AT_FDCWD, "/tmp/vD.svlt", O_RDONLY|O_CLOEXEC) = 3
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
Afirmación: parcial. Flujo de syscalls.
Evidencia: traza.

## T12
Afirmación: D **no** tiene anti-debug: `exit=0` bajo strace (su protección es la ofuscación de
cadenas, no el anti-debug).
Evidencia:
```
$ strace -f -o /dev/null ./secvault-D --password-stdin list /tmp/vD.svlt; echo $?
0
```
