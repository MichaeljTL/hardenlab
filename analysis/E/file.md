---
label: E
tool: file
tool_version: file-5.47
config: default
analyst: MichaeljTL
release: bin-v2
binary_sha256: fdd9156ac83853c6f453d6fda23be126fd2f1e70ba968b9e1b6e5b8ffe945a00
order: 5
time_min: 5
scores: {T1: 1, T2: 1, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: 1}
misread: []
scorer: MichaeljTL
---

## T1
Afirmación: ELF64 LSB **executable (EXEC, no PIE)**, x86-64, **estáticamente enlazado** y **stripped**,
con BuildID.
Evidencia:
```
$ file secvault-E
secvault-E: ELF 64-bit LSB executable, x86-64, version 1 (GNU/Linux), statically linked,
BuildID[sha1]=63f7970c..., for GNU/Linux 3.2.0, stripped
```

## T2
Afirmación: "statically linked"; `file` no nombra bibliotecas.
Evidencia: salida de T1.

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
Afirmación: `file` describe un ELF estático normal; no reporta empaquetado (a diferencia de F, no dice
"no section header").
Evidencia: salida de T1 (sin indicio de empaquetador).
