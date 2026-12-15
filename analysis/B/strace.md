---
label: B
tool: strace
tool_version: 7.3
config: -f -e trace=openat,read,write
analyst: MichaeljTL
release: bin-v1
binary_sha256: a668fe5a6f610a001fb92d31473a845da64bbdb89bb302be281bd6a961aaa2ef
order: 2
time_min: 15
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: na.
Evidencia: —

## T2
Afirmación: parcial — enlazado dinámico visible en la carga.
Evidencia: acceso a `/etc/ld.so.preload`, carga del intérprete y de libsodium/libc.

## T3
Afirmación: na.
Evidencia: —

## T4
Afirmación: ruta del archivo de bóveda observada.
Evidencia:
```
$ strace -e openat ./secvault-B --password-stdin list /tmp/v.svlt
openat(AT_FDCWD, "/tmp/v.svlt", O_RDONLY|O_CLOEXEC) = 3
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
Afirmación: parcial. `read`/`write` sobre el fd del `.svlt` dan tamaños de I/O.
Evidencia: `read(3, ...)`/`write` sobre el fd del vault.

## T9
Afirmación: na.
Evidencia: —

## T10
Afirmación: na.
Evidencia: —

## T11
Afirmación: parcial. La traza muestra el flujo (apertura del vault, getrandom, I/O).
Evidencia: secuencia de syscalls en la traza.

## T12
Afirmación: B **no** tiene anti-debug: corre bajo strace, `exit=0`.
Evidencia:
```
$ strace -f -o /dev/null ./secvault-B --password-stdin list /tmp/v.svlt; echo $?
0
```
