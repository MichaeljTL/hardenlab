---
label: A
tool: gdb
tool_version: 18.1 (Debian)
config: -batch; breakpoints por dirección (stripped)
analyst: MichaeljTL
release: bin-v1
binary_sha256: 989209af21e1d58be5c84a94135d89e21e59be1d4fdfbcd331f53b9645f0b082
order: 1
time_min: 25
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: gdb carga A pero **sin símbolos propios** (stripped): `info functions sv_` no encuentra
funciones `sv_*`.
Evidencia:
```
$ gdb -q -batch -ex 'info functions sv_' secvault-A | grep -c sv_
1      # (solo la línea de cabecera; 0 funciones reales)
```

## T2
Afirmación: na — ver ltrace.
Evidencia: —

## T3
Afirmación: las cadenas se leen en memoria en ejecución (en A ya están en claro).
Evidencia: `x/s` sobre `.rodata` en una parada.

## T4
Afirmación: na.
Evidencia: —

## T5
Afirmación: no se recuperan nombres (stripped); habría que renombrar manualmente por dirección.
Evidencia: salida de T1.

## T6
Afirmación: no se recupera (sin tipos).
Evidencia: —

## T7
Afirmación: na — ver ltrace.
Evidencia: —

## T8
Afirmación: na — ver strace.
Evidencia: —

## T9
Afirmación: observable pero no trivial: sin símbolos hay que localizar la rutina de licencia por
dirección (ver `radare2.md`/`ghidra.md`) antes de instrumentar.
Evidencia: `info functions` sin `sv_license_check`.

## T10
Afirmación: el bypass es posible con la misma técnica que B pero exige primero la dirección de la
rutina de licencia (stripped). La demostración reproducible quedó hecha sobre B; en A sería parcheo
en la dirección hallada.
Evidencia: método en `analysis/B/gdb.md` T10.

## T11
Afirmación: recorrible con `starti`/`stepi`, pero sin nombres el flujo no es legible directamente.
Evidencia: —

## T12
Afirmación: A **no** tiene anti-debug: corre bajo gdb/strace sin salir con TAMPER.
Evidencia: `run ... list` bajo gdb → sale 0; `strace` A → `exit=0`.
