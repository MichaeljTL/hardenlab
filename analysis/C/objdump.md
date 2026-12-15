---
label: C
tool: objdump
tool_version: 2.47.50.20261120
config: -f -h -t -d
analyst: MichaeljTL
release: bin-v1
binary_sha256: cbe9fa39d3e6bfb74d7c32be6b231d00b3b94d7721d16a3749be98f2a60c74e3
order: 3
time_min: 25
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: `elf64-x86-64`, `i386:x86-64`; sin flag `DYNAMIC` (estático).
Evidencia:
```
$ objdump -f secvault-C
architecture: i386:x86-64, flags 0x00000102: EXEC_P, D_PAGED
start address 0x0000000000401b60
```

## T2
Afirmación: no se recuperó nada con esta herramienta (estático; sin tabla de símbolos dinámicos).
Evidencia: —

## T3
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T4
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T5
Afirmación: `objdump -t` no lista funciones propias (0 símbolos `F`): stripped. El código se
desensambla con `-d`, pero todo aparece sin nombre y mezclado con la libc estática.
Evidencia:
```
$ objdump -t secvault-C | grep -c ' F '
0
```

## T6
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T7
Afirmación: sin símbolos ni PLT con nombres (estático), objdump no permite nombrar las primitivas de
cripto; el código de libsodium está enlazado e inlineado sin etiquetas.
Evidencia: `objdump -d secvault-C` no muestra llamadas `<crypto_*@plt>` (no hay PLT dinámico).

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
Afirmación: el desensamblado está disponible, pero sin símbolos ni límites de función claros el flujo
del CLI no es directamente legible con solo objdump.
Evidencia: `objdump -d secvault-C` produce desensamblado sin nombres de función.

## T12
Afirmación: `objdump -h` muestra secciones normales, sin empaquetado.
Evidencia: salida de `objdump -h secvault-C`.
