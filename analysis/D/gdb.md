---
label: D
tool: gdb
tool_version: 18.1 (Debian)
config: -batch; breakpoints por dirección (stripped)
analyst: MichaeljTL
release: bin-v1
binary_sha256: e52eaf0e3823c73db42738056ff0bc4f43627835ac8db9b7a27d2db4b7045d32
order: 4
time_min: 30
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: gdb carga D; estático y **stripped** (sin funciones `sv_*`).
Evidencia:
```
$ gdb -q -batch -ex 'info functions sv_' secvault-D | grep -c sv_
1      # (solo cabecera; 0 funciones reales)
```

## T2
Afirmación: na.
Evidencia: —

## T3
Afirmación: **hallazgo dinámico**: aunque las cadenas están cifradas en disco (ver `strings.md` de D),
**en ejecución se descifran** y el programa imprime los mensajes en claro; en gdb se leerían en
memoria tras el descifrado. El `Uso:` sale en español al correrlo.
Evidencia: `./secvault-D` (sin args) imprime "Uso: secvault ..." en claro, pese a `strings` vacío.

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
Afirmación: na.
Evidencia: —

## T8
Afirmación: na — ver strace.
Evidencia: —

## T9
Afirmación: observable tras localizar la rutina por dirección (stripped).
Evidencia: —

## T10
Afirmación: bypass por la técnica de B, previa localización de dirección; demostración reproducible
hecha sobre B.
Evidencia: `analysis/B/gdb.md` T10.

## T11
Afirmación: recorrible con `stepi`, sin nombres.
Evidencia: —

## T12
Afirmación: D **no** tiene anti-debug (corre bajo gdb/strace sin TAMPER); su protección es la
ofuscación de cadenas, que se neutraliza simplemente **dejándolo correr** (las descifra en memoria).
Evidencia: `strace` D → `exit=0`; mensajes en claro en ejecución (T3).
