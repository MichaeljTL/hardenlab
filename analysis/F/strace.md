---
label: F
tool: strace
tool_version: 7.3
config: -f -e trace=openat
analyst: MichaeljTL
release: bin-v2
binary_sha256: 564bc9e4e37872617ef367fb8bebb0088288140b9a8e2654dad1f8f1027257f6
order: 6
time_min: 20
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: estático empaquetado; el stub UPX se descomprime en memoria al arrancar.
Evidencia: corrida normal `exit=0`; bajo strace salta el anti-debug (T12).

## T2
Afirmación: estático.
Evidencia: no carga `.so`.

## T3
Afirmación: na.
Evidencia: —

## T4
Afirmación: se observa la lectura de `/proc/self/status` (anti-debug), tras la descompresión.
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
Afirmación: na — sale por anti-debug antes de operar.
Evidencia: T12.

## T9
Afirmación: na.
Evidencia: —

## T10
Afirmación: na.
Evidencia: —

## T11
Afirmación: na — flujo cortado por anti-debug.
Evidencia: T12.

## T12
Afirmación: **UPX + anti-debug**. Bajo strace, tras desempacarse en memoria, F abre
`/proc/self/status` y sale con **código 10 (TAMPER)**, igual que E. Corrida normal: `exit=0`.
Confirma que bajo el empaquetador hay el mismo anti-debug.
Evidencia:
```
$ strace -f -e trace=openat ./secvault-F --password-stdin list /tmp/vf.svlt
... openat(AT_FDCWD, "/proc/self/status", O_RDONLY) = 3
$ strace -f -o /dev/null ./secvault-F ... ; echo $?     # => 10
# normal (sin strace): exit=0
```
Neutralización: `upx -d` (ver `strings.md`) + redirección de `/proc/self/status` (ver
`analysis/E/gdb.md` T12).
