---
label: F
tool: binwalk
tool_version: 2.4.3
config: default (y -E para entropía)
analyst: MichaeljTL
release: bin-v2
binary_sha256: 564bc9e4e37872617ef367fb8bebb0088288140b9a8e2654dad1f8f1027257f6
order: 6
time_min: 5
scores: {T1: 1, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: 1}
misread: []
scorer: MichaeljTL
---

## T1
Afirmación: ELF de 64 bits LSB executable, x86-64; binwalk detecta un segundo "ELF" interno
(el stub + payload), típico de empaquetado.
Evidencia:
```
$ binwalk secvault-F
0     0x0    ELF, 64-bit LSB executable, AMD x86-64, version 1 (GNU/Linux)
272   0x110  ELF, 64-bit LSB processor-specific, (GNU/Linux)
```

## T2
Afirmación: no se recupera con esta herramienta.
Evidencia: —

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
Afirmación: **empaquetado confirmado por entropía**. A diferencia de los demás (entropía baja al
inicio), F tiene entropía **alta y uniforme desde el principio** (~0.79 y subiendo a ~0.95), señal de
datos comprimidos. binwalk además halla el copyright de UPX.
Evidencia:
```
$ binwalk secvault-F
434836  0x6A294  Copyright string: "Copyright (C) 1996-2024 the UPX Team. All Rights Reserved. $"
$ binwalk -E secvault-F
0      0x0     Falling entropy edge (0.791888)
1024   0x400   Rising entropy edge (0.954126)
22528  0x5800  Rising entropy edge (0.952827)
```

## Verificación posterior (#20)
Auditoría de cierre, 2026-12-16. La firma `ELF, 64-bit LSB processor-specific` que binwalk reporta en
`0x110` se verificó sobre el binario de la Release (SHA-256 `564bc9e4...`): en ese offset hay un magic ELF
real (`7f 45 4c 46 02 01 01 03`), una cabecera embebida propia del stub de UPX, no una firma inventada.
Por lo tanto no es un falso positivo y T12 no se marca como mal interpretado.
