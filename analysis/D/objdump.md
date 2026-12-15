---
label: D
tool: objdump
tool_version: 2.47.50.20261120
config: -f -h -t -d
analyst: MichaeljTL
release: bin-v1
binary_sha256: e52eaf0e3823c73db42738056ff0bc4f43627835ac8db9b7a27d2db4b7045d32
order: 4
time_min: 25
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: `elf64-x86-64`, `i386:x86-64`, flags `0x102` (EXEC_P, D_PAGED; sin HAS_SYMS → stripped).
Entrada en `0x401b60`.
Evidencia:
```
$ objdump -f secvault-D
architecture: i386:x86-64, flags 0x00000102: EXEC_P, D_PAGED
start address 0x0000000000401b60
```

## T2
Afirmación: no se recuperó nada con esta herramienta (estático).
Evidencia: —

## T3
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T4
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T5
Afirmación: `objdump -t` no lista funciones propias (0 símbolos `F`): stripped.
Evidencia:
```
$ objdump -t secvault-D | grep -c ' F '
0
```

## T6
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T7
Afirmación: sin PLT con nombres (estático); objdump no permite nombrar las primitivas de cripto.
Evidencia: `objdump -d secvault-D` no muestra llamadas `<crypto_*@plt>`.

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
Afirmación: el desensamblado está disponible pero sin símbolos; el flujo no es legible con solo objdump.
Evidencia: `objdump -d secvault-D` desensambla sin nombres.

## T12
Afirmación: `objdump -h` muestra secciones normales, sin empaquetado.
Evidencia: salida de `objdump -h secvault-D`.
