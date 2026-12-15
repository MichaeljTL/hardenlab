---
label: C
tool: readelf
tool_version: 2.47.50.20261120
config: -h -d -S -l --dyn-syms
analyst: MichaeljTL
release: bin-v1
binary_sha256: cbe9fa39d3e6bfb74d7c32be6b231d00b3b94d7721d16a3749be98f2a60c74e3
order: 3
time_min: 20
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: tipo `EXEC` (no PIE), x86-64. **No hay sección dinámica** (estático) y **no hay `.symtab`
ni `.debug_*`** (stripped, sin DWARF).
Evidencia:
```
$ readelf -h secvault-C | grep Type:
  Type:  EXEC (Executable file)
$ readelf -d secvault-C
  (no dynamic section)
$ readelf -SW secvault-C | awk '{print $2}' | grep -E '^\.(symtab|debug|dynsym)'
  (sin salida)
```

## T2
Afirmación: al ser estático no hay entradas `NEEDED`; readelf no permite nombrar las bibliotecas
embebidas.
Evidencia: `readelf -d secvault-C` → "no dynamic section".

## T3
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T4
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T5
Afirmación: sin `.symtab` ni `.dynsym` propios; readelf no identifica funciones propias.
Evidencia: lista de secciones sin `.symtab`.

## T6
Afirmación: no se recuperó nada con esta herramienta (sin DWARF).
Evidencia: —

## T7
Afirmación: no se recuperó nada con esta herramienta (sin símbolos de libsodium; está estáticamente
enlazado y stripped).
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
Afirmación: secciones ELF normales, sin empaquetado; es un binario estático grande, no un contenedor
comprimido.
Evidencia: `readelf -SW secvault-C` lista `.text`, `.rodata`, `.data`, `.bss`, etc.
