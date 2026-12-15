---
label: C
tool: binwalk
tool_version: 2.4.3
config: default (y -E para entropía)
analyst: MichaeljTL
release: bin-v1
binary_sha256: cbe9fa39d3e6bfb74d7c32be6b231d00b3b94d7721d16a3749be98f2a60c74e3
order: 3
time_min: 5
scores: {T1: 1, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: 1}
misread: []
scorer: MichaeljTL
---

## T1
Afirmación: ELF de 64 bits LSB, x86-64, version 1 (SYSV).
Evidencia:
```
$ binwalk secvault-C
0  0x0  ELF, 64-bit LSB ... AMD x86-64, version 1 (SYSV)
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
Afirmación: la entropía arranca baja (~0.31); hacia el final hay zonas de mayor entropía (datos de la
libc estática), pero no hay firma de empaquetador (UPX). No se observa empaquetado.
Evidencia:
```
$ binwalk -E secvault-C
0        0x0      Falling entropy edge (0.308926)
766976   0xBB400  Falling entropy edge (0.743346)
848896   0xCF400  Rising entropy edge (0.976085)
```
