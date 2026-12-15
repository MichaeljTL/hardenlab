---
label: E
tool: objdump
tool_version: 2.47.50.20261120
config: -f -h -t
analyst: MichaeljTL
release: bin-v2
binary_sha256: fdd9156ac83853c6f453d6fda23be126fd2f1e70ba968b9e1b6e5b8ffe945a00
order: 5
time_min: 15
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: `elf64-x86-64`, EXEC (no PIE), estático; sin flag `DYNAMIC`.
Evidencia:
```
$ objdump -f secvault-E
architecture: i386:x86-64, flags 0x00000102: EXEC_P, D_PAGED
```

## T2
Afirmación: no se recupera (estático).
Evidencia: —

## T3
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T4
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T5
Afirmación: `objdump -t` no lista funciones propias (0 símbolos `F`): stripped.
Evidencia:
```
$ objdump -t secvault-E | grep -c ' F '
0
```

## T6
Afirmación: no se recupera.
Evidencia: —

## T7
Afirmación: sin PLT externo con nombres (estático); no se nombran primitivas de cripto.
Evidencia: `objdump -d secvault-E` no muestra `<crypto_*@plt>`.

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
Afirmación: el desensamblado está disponible pero sin símbolos; el flujo no es legible con solo
objdump.
Evidencia: `objdump -d secvault-E` desensambla sin nombres.

## T12
Afirmación: `objdump -h` muestra secciones normales, sin empaquetado.
Evidencia: salida de `objdump -h secvault-E`.
