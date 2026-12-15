---
label: C
tool: ltrace
tool_version: 0.7.91
config: default
analyst: MichaeljTL
release: bin-v1
binary_sha256: cbe9fa39d3e6bfb74d7c32be6b231d00b3b94d7721d16a3749be98f2a60c74e3
order: 3
time_min: 10
scores: {T1: na, T2: 1, T3: na, T4: na, T5: na, T6: na, T7: 0, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: MichaeljTL
---

## T1
Afirmación: parcial — la propia incapacidad de ltrace confirma el enlazado **estático**.
Evidencia: ver T7.

## T2
Afirmación: estático: no hay frontera de biblioteca que interceptar.
Evidencia: ver T7.

## T3
Afirmación: na.
Evidencia: —

## T4
Afirmación: na.
Evidencia: —

## T5
Afirmación: na.
Evidencia: —

## T6
Afirmación: na.
Evidencia: —

## T7
Afirmación: **no se recupera**: ltrace no puede instrumentar un binario estático (sin `.dynsym`), así
que no observa las primitivas de cripto. Para cripto en estático hay que usar gdb/Ghidra.
Evidencia:
```
$ ltrace ./secvault-C --password-stdin list /tmp/vC.svlt
Couldn't find .dynsym or .dynstr in "/proc/.../exe"
```

## T8
Afirmación: na.
Evidencia: —

## T9
Afirmación: na.
Evidencia: —

## T10
Afirmación: na.
Evidencia: —

## T11
Afirmación: na.
Evidencia: —

## T12
Afirmación: na — ltrace no aplica aquí.
Evidencia: salida de T7.
