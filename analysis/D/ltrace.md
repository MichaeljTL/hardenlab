---
label: D
tool: ltrace
tool_version: 0.7.91
config: default
analyst: MichaeljTL
release: bin-v1
binary_sha256: e52eaf0e3823c73db42738056ff0bc4f43627835ac8db9b7a27d2db4b7045d32
order: 4
time_min: 10
scores: {T1: na, T2: 1, T3: na, T4: na, T5: na, T6: na, T7: 0, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: MichaeljTL
---

## T1
Afirmación: parcial — ltrace confirma enlazado **estático** por no poder instrumentar.
Evidencia: ver T7.

## T2
Afirmación: estático.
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
Afirmación: **no se recupera**: ltrace falla sobre estático (sin `.dynsym`).
Evidencia:
```
$ ltrace ./secvault-D --password-stdin list /tmp/vD.svlt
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
Afirmación: na — ltrace no aplica.
Evidencia: salida de T7.
