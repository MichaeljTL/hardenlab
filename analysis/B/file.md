---
label: B
tool: file
tool_version: file-5.47
config: default
analyst: MichaeljTL
release: bin-v1
binary_sha256: a668fe5a6f610a001fb92d31473a845da64bbdb89bb302be281bd6a961aaa2ef
order: 2
time_min: 5
scores: {T1: 1, T2: 1, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: 1}
misread: []
scorer: MichaeljTL
---

## T1
Afirmación: ELF64 LSB PIE x86-64, enlazado dinámicamente, con `BuildID`, **con `debug_info` y not
stripped**. La presencia de información de depuración es un hallazgo clave.
Evidencia:
```
$ file secvault-B
secvault-B: ELF 64-bit LSB pie executable, x86-64, version 1 (SYSV), dynamically linked,
interpreter /lib64/ld-linux-x86-64.so.2, BuildID[sha1]=98d6b4c1..., for GNU/Linux 3.2.0,
with debug_info, not stripped
```

## T2
Afirmación: indica "dynamically linked"; no nombra bibliotecas.
Evidencia: salida de T1.

## T3
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T4
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T5
Afirmación: no se recuperó nada con esta herramienta (pero señala "not stripped", útil para otras).
Evidencia: salida de T1.

## T6
Afirmación: no se recuperó nada con esta herramienta (señala "with debug_info").
Evidencia: salida de T1.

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
Afirmación: describe un ELF estándar, sin indicios de empaquetado.
Evidencia: salida de T1 (sin mención de UPX ni datos comprimidos).
