---
label: C
tool: file
tool_version: file-5.47
config: default
analyst: MichaeljTL
release: bin-v1
binary_sha256: cbe9fa39d3e6bfb74d7c32be6b231d00b3b94d7721d16a3749be98f2a60c74e3
order: 3
time_min: 5
scores: {T1: 1, T2: 1, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: 1}
misread: []
scorer: MichaeljTL
---

## T1
Afirmación: ELF64 LSB **executable (EXEC, no PIE)**, x86-64, **estáticamente enlazado** y **stripped**,
con BuildID. No hay intérprete dinámico.
Evidencia:
```
$ file secvault-C
secvault-C: ELF 64-bit LSB executable, x86-64, version 1 (GNU/Linux), statically linked,
BuildID[sha1]=97f40e13..., for GNU/Linux 3.2.0, stripped
```

## T2
Afirmación: "statically linked": las bibliotecas están embebidas; `file` no las nombra.
Evidencia: salida de T1.

## T3
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T4
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T5
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T6
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T7
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T8
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T9
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T10
Afirmación: no se recuperó nada con esta herramienta (no ejecuta el binario).
Evidencia: —

## T11
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T12
Afirmación: describe un ELF estándar; `file` no reporta empaquetado.
Evidencia: salida de T1.
