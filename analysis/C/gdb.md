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
scores: {T1: 1, T2: 0, T3: 1, T4: 0, T5: 0, T6: 0, T7: 0, T8: 0, T9: 0, T10: 1, T11: 1, T12: 1}
misread: []
scorer: MichaeljTL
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
