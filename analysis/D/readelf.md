---
label: D
tool: readelf
tool_version: 2.47.50.20261120
config: -h -d -S -l --dyn-syms
analyst: MichaeljTL
release: bin-v1
binary_sha256: e52eaf0e3823c73db42738056ff0bc4f43627835ac8db9b7a27d2db4b7045d32
order: 4
time_min: 20
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: tipo `EXEC` (no PIE), x86-64, estático, sin `.symtab` ni `.debug_*` (stripped).
Evidencia:
```
$ readelf -h secvault-D | grep Type:
  Type:  EXEC (Executable file)
$ readelf -d secvault-D
  (no dynamic section)
$ readelf -SW secvault-D | awk '{print $2}' | grep -E '^\.(symtab|debug|dynsym)'
  (sin salida)
```

## T2
Afirmación: estático; sin entradas `NEEDED`.
Evidencia: `readelf -d secvault-D` → "no dynamic section".

## T3
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T4
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T5
Afirmación: sin símbolos; readelf no identifica funciones propias.
Evidencia: lista de secciones sin `.symtab`.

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
Afirmación: secciones ELF normales, sin empaquetado. readelf no distingue D de C por sí solo; la
diferencia (cifrado de cadenas) se ve con strings.
Evidencia: `readelf -SW secvault-D` lista secciones estándar.
