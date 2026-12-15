---
label: A
tool: strace
tool_version: 7.3
config: -f -e trace=openat,read,write
analyst: MichaeljTL
release: bin-v1
binary_sha256: 989209af21e1d58be5c84a94135d89e21e59be1d4fdfbcd331f53b9645f0b082
order: 1
time_min: 15
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: na.
Evidencia: —

## T2
Afirmación: parcial — las llamadas de carga muestran el enlazado dinámico (`ld.so`, mmap de libs).
Evidencia: `strace` muestra el acceso a `/etc/ld.so.preload` y la carga del intérprete.

## T3
Afirmación: na.
Evidencia: —

## T4
Afirmación: se observa la **ruta del archivo de bóveda** abierta en ejecución.
Evidencia:
```
$ strace -e openat ./secvault-A --password-stdin list /tmp/vA.svlt
openat(AT_FDCWD, "/tmp/vA.svlt", O_RDONLY|O_CLOEXEC) = 3
```

## T5
Afirmación: na.
Evidencia: —

## T6
Afirmación: na.
Evidencia: —

## T7
Afirmación: na — ver ltrace.
Evidencia: —

## T8
Afirmación: parcial. Las `read`/`write` sobre el fd del `.svlt` revelan tamaños de I/O del formato.
Evidencia: `read(3, ...)` sobre el fd del vault.

## T9
Afirmación: na.
Evidencia: —

## T10
Afirmación: na.
Evidencia: —

## T11
Afirmación: parcial. La traza de syscalls muestra el flujo de alto nivel (apertura del vault,
getrandom, I/O).
Evidencia: secuencia de `openat`/`read`/`getrandom` en la traza.

## T12
Afirmación: A **no** tiene anti-debug: corre bajo strace hasta el final, `exit=0`.
Evidencia:
```
$ strace -f -o /dev/null ./secvault-A --password-stdin list /tmp/vA.svlt; echo $?
0
```
