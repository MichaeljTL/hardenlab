---
label: F
tool: objdump
tool_version: 2.47.50.20261120
config: -f -h -t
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
Afirmación: `elf64-x86-64`, EXEC. `objdump` no puede trabajar con secciones (no hay tabla): avisa que
no reconoce el formato de secciones, coherente con empaquetado.
Evidencia:
```
$ objdump -f secvault-F
architecture: i386:x86-64, flags 0x00000102: EXEC_P, D_PAGED
$ objdump -h secvault-F      # sin secciones (o "not recognized")
```

## T2
Afirmación: no se recupera.
Evidencia: —

## T3
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T4
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T5
Afirmación: 0 símbolos de función (sin tabla de secciones ni símbolos).
Evidencia:
```
$ objdump -t secvault-F | grep -c ' F '
0
```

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
Afirmación: `objdump -d` no desensambla de forma útil: sin secciones, la mayoría del cuerpo es el
payload comprimido (no código hasta desempacar).
Evidencia: `objdump -d secvault-F` sin secciones de código reconocibles.

## T12
Afirmación: la incapacidad de objdump para listar secciones/desensamblar es síntoma de empaquetado;
hay que desempacar antes (ver `strings.md`).
Evidencia: salida de T1/T5 (sin secciones, 0 símbolos).
