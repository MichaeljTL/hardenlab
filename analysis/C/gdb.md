---
label: C
tool: gdb
tool_version: 18.1 (Debian)
config: -batch; breakpoints por dirección (stripped)
analyst: MichaeljTL
release: bin-v1
binary_sha256: cbe9fa39d3e6bfb74d7c32be6b231d00b3b94d7721d16a3749be98f2a60c74e3
order: 3
time_min: 25
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: gdb carga C; estático y **stripped** (sin funciones `sv_*`).
Evidencia:
```
$ gdb -q -batch -ex 'info functions sv_' secvault-C | grep -c sv_
1      # (solo cabecera; 0 funciones reales)
```

## T2
Afirmación: na.
Evidencia: —

## T3
Afirmación: cadenas en memoria legibles en ejecución (en C ya están en claro estáticamente).
Evidencia: `x/s` sobre `.rodata`.

## T4
Afirmación: na.
Evidencia: —

## T5
Afirmación: no se recuperan nombres (stripped).
Evidencia: salida de T1.

## T6
Afirmación: no se recupera.
Evidencia: —

## T7
Afirmación: na (ltrace tampoco sirve en estático).
Evidencia: —

## T8
Afirmación: na — ver strace.
Evidencia: —

## T9
Afirmación: observable tras localizar la rutina por dirección (stripped).
Evidencia: —

## T10
Afirmación: bypass por la misma técnica que B, previa localización de la dirección (stripped);
demostración reproducible hecha sobre B.
Evidencia: `analysis/B/gdb.md` T10.

## T11
Afirmación: recorrible con `stepi` pero sin nombres.
Evidencia: —

## T12
Afirmación: C **no** tiene anti-debug: corre bajo gdb/strace sin TAMPER.
Evidencia: `strace` C → `exit=0`.
