---
label: E
tool: gdb
tool_version: 18.1 (Debian)
config: -batch -x script; parcheo de cadena para neutralizar
analyst: MichaeljTL
release: bin-v2
binary_sha256: fdd9156ac83853c6f453d6fda23be126fd2f1e70ba968b9e1b6e5b8ffe945a00
order: 5
time_min: 40
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: estático, **stripped** (sin `sv_*`), y **con anti-debug**: bajo gdb el proceso termina
con código 10 (TAMPER) nada más detectar el trazador.
Evidencia:
```
$ gdb -q -batch -ex 'run --password-stdin list /tmp/ve.svlt < pw.txt' -ex 'print $_exitcode' ./secvault-E
[Inferior 1 (process ...) exited with code 012]    # 012 octal = 10
$1 = 10
```

## T2
Afirmación: na.
Evidencia: —

## T3
Afirmación: las cadenas de usuario están cifradas en disco; en ejecución se descifran, pero el
anti-debug impide observarlas cómodamente bajo gdb hasta neutralizarlo (ver T12).
Evidencia: salida de T1 (sale antes de operar).

## T4
Afirmación: na.
Evidencia: —

## T5
Afirmación: no se recuperan nombres (stripped).
Evidencia: `info functions sv_` sin resultados.

## T6
Afirmación: no se recupera.
Evidencia: —

## T7
Afirmación: na.
Evidencia: —

## T8
Afirmación: na — ver strace.
Evidencia: —

## T9
Afirmación: tras neutralizar el anti-debug (T12), la rutina de licencia es instrumentable como en los
otros estáticos (previa localización por dirección).
Evidencia: `E_nodbg` corre bajo gdb (T12).

## T10
Afirmación: el bypass requiere primero neutralizar el anti-debug (T12) y luego aplicar la técnica de
B. Demostración reproducible del bypass hecha sobre B.
Evidencia: `analysis/B/gdb.md` T10 + neutralización en T12.

## T11
Afirmación: no observable hasta neutralizar el anti-debug.
Evidencia: T1.

## T12
Afirmación: **anti-debug detectado y NEUTRALIZADO**. Detección: bajo gdb sale con TAMPER (T1).
Neutralización (binario estático → sin LD_PRELOAD): se redirige la cadena `/proc/self/status`
(offset de archivo `708637`, 17 bytes) a `/tmp/zz/zz/status`, un archivo propio con `TracerPid: 0`.
El binario parcheado `E_nodbg` corre bajo gdb **y** strace sin TAMPER (exit 0).
Evidencia:
```
$ grep -aboF /proc/self/status secvault-E   # 708637:/proc/self/status
$ mkdir -p /tmp/zz/zz; printf 'TracerPid:\t0\n' > /tmp/zz/zz/status
$ printf /tmp/zz/zz/status | dd of=E_nodbg bs=1 seek=708637 conv=notrunc
$ gdb -q -batch -ex 'run --password-stdin list /tmp/ve.svlt < pw.txt' -ex 'print $_exitcode' ./E_nodbg
[Inferior 1 exited normally]
$1 = 0
```
(También pendiente, alternativa: parchear la comparación de TracerPid tras localizarla.)
