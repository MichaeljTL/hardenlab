---
label: F
tool: file
tool_version: file-5.47
config: default
analyst: MichaeljTL
release: bin-v2
binary_sha256: 564bc9e4e37872617ef367fb8bebb0088288140b9a8e2654dad1f8f1027257f6
order: 6
time_min: 5
scores: {T1: 1, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: 1}
misread: []
scorer: MichaeljTL
---

## T1
Afirmación: ELF64 LSB executable (EXEC), x86-64, estático, **sin tabla de secciones** ("no section
header"): firma típica de binario empaquetado.
Evidencia:
```
$ file secvault-F
secvault-F: ELF 64-bit LSB executable, x86-64, version 1 (GNU/Linux), statically linked,
no section header
```

## T2
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T3
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T4
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T5
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T6
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T7
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T8
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T9
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T10
Afirmación: no se recupera con esta herramienta (no ejecuta el binario).
Evidencia: —

## T11
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T12
Afirmación: **indicio de empaquetado**: "no section header" es lo que deja un empaquetador (UPX)
al fusionar/eliminar la tabla de secciones. Confirmado con strings/binwalk.
Evidencia: salida de T1.
