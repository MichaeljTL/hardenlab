---
label: B
tool: binwalk
tool_version: 2.4.3
config: default (y -E para entropía)
analyst: MichaeljTL
release: bin-v1
binary_sha256: a668fe5a6f610a001fb92d31473a845da64bbdb89bb302be281bd6a961aaa2ef
order: 2
time_min: 5
scores: {T1: 1, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: 1}
misread: []
scorer: MichaeljTL
---

## T1
Afirmación: ELF de 64 bits LSB, x86-64, version 1 (SYSV).
Evidencia:
```
$ binwalk secvault-B
0  0x0  ELF, 64-bit LSB shared object, AMD x86-64, version 1 (SYSV)
```

## T2
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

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
Afirmación: entropía baja (`binwalk -E` ~0.29), consistente con binario no empaquetado.
Evidencia:
```
$ binwalk -E secvault-B
0  0x0  Falling entropy edge (0.292175)
```
