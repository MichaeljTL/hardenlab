---
label: E
tool: readelf
tool_version: 2.47.50.20261120
config: -h -d -S -l -p .comment
analyst: MichaeljTL
release: bin-v2
binary_sha256: fdd9156ac83853c6f453d6fda23be126fd2f1e70ba968b9e1b6e5b8ffe945a00
order: 5
time_min: 20
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: tipo `EXEC` (no PIE), x86-64, estático, **stripped** (sin `.symtab`/`.debug_*`).
Compilado con **GCC (Debian 16.2.0-5) 16.2.0** (sección `.comment`). 24 secciones estándar.
Evidencia:
```
$ readelf -h secvault-E | grep Type:        # EXEC
$ readelf -d secvault-E                      # no dynamic section
$ readelf -p .comment secvault-E
  [     0]  GCC: (Debian 16.2.0-5) 16.2.0
$ readelf -SW secvault-E | grep -oE '\.[a-z._]+' | sort -u
.bss .comment .data .data.rel.ro .eh_frame .got .got.plt .init .plt .rela.plt .rodata .text ...
```

## T2
Afirmación: estático; sin entradas `NEEDED`.
Evidencia: `readelf -d secvault-E` → "There is no dynamic section in this file."

## T3
Afirmación: no se recupera (readelf no lista cadenas de usuario).
Evidencia: —

## T4
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T5
Afirmación: sin `.symtab`; readelf no identifica funciones propias.
Evidencia: lista de secciones sin `.symtab`.

## T6
Afirmación: no se recupera (sin DWARF).
Evidencia: —

## T7
Afirmación: no se recupera (estático + stripped, sin símbolos de libsodium).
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
Afirmación: secciones ELF normales, sin empaquetado (hay tabla de secciones completa, a diferencia de
F). No se observan secciones anómalas; la detección de anti-debug/integridad se ve con `strings`
(TracerPid/HRDN-INTEGRITY), no con readelf.
Evidencia: `readelf -SW secvault-E` → 24 secciones con cabecera; `.text`, `.rodata`, etc. presentes.
