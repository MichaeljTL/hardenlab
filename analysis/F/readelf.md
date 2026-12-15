---
label: F
tool: readelf
tool_version: 2.47.50.20261120
config: -h -d -S -l
analyst: MichaeljTL
release: bin-v2
binary_sha256: 564bc9e4e37872617ef367fb8bebb0088288140b9a8e2654dad1f8f1027257f6
order: 6
time_min: 15
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: tipo `EXEC`, x86-64. **No hay tabla de secciones** (0 secciones) y no hay sección
dinámica: coherente con un binario empaquetado (el empaquetador deja solo cabeceras de programa).
Evidencia:
```
$ readelf -h secvault-F | grep -E 'Type:|Number of section headers'
  Type: EXEC (Executable file)
  Number of section headers: 0
$ readelf -SW secvault-F
There are no sections in this file.
$ readelf -d secvault-F
There is no dynamic section in this file.
```

## T2
Afirmación: no se recupera (sin secciones ni dinámica).
Evidencia: salida de T1.

## T3
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T4
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T5
Afirmación: no se recupera (sin `.symtab` ni secciones).
Evidencia: "There are no sections in this file."

## T6
Afirmación: no se recupera.
Evidencia: —

## T7
Afirmación: no se recupera.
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
Afirmación: **confirma empaquetado**: `readelf -l` muestra pocos segmentos de programa de alta ocupación
y cero secciones, patrón de UPX. El contenido real (secciones, símbolos) solo reaparece tras
desempacar (ver `strings.md`/`binwalk.md`).
Evidencia:
```
$ readelf -l secvault-F        # segmentos LOAD; 0 secciones mapeadas
$ readelf -S secvault-F        # There are no sections in this file.
```
