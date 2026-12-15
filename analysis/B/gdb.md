---
label: B
tool: gdb
tool_version: 18.1 (Debian)
config: -batch -x script; break por símbolo
analyst: MichaeljTL
release: bin-v1
binary_sha256: a668fe5a6f610a001fb92d31473a845da64bbdb89bb302be281bd6a961aaa2ef
order: 2
time_min: 40
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: gdb carga B con información de depuración; reconoce funciones por nombre (DWARF).
Evidencia: `gdb -batch -ex 'info functions sv_' secvault-B` lista 17 funciones `sv_*`.

## T2
Afirmación: na — se ve mejor con ltrace/readelf.
Evidencia: —

## T3
Afirmación: las cadenas se inspeccionan en memoria en ejecución (en B ya están en claro).
Evidencia: `x/s` sobre los literales del `.rodata` durante una parada.

## T4
Afirmación: na (parcial) — gdb no es la vía principal.
Evidencia: —

## T5
Afirmación: **17 funciones propias** con nombre y firma accesibles.
Evidencia:
```
$ gdb -q -batch -ex 'info functions sv_' secvault-B | grep -c sv_
17
```

## T6
Afirmación: parcial — con DWARF, `ptype struct sv_vault` imprime los campos (reconstrucción formal ya
documentada en `ghidra.md`).
Evidencia: `ptype` disponible por los tipos del DWARF.

## T7
Afirmación: na — ver ltrace.
Evidencia: —

## T8
Afirmación: na — ver strace (I/O del archivo).
Evidencia: —

## T9
Afirmación: se **observa** la decisión de licencia en vivo: al parar en `sv_license_check` y ejecutar
`finish`, el valor de retorno distingue `SV_OK`/`SV_ERR_LICENSE`.
Evidencia: `break sv_license_check` + `finish` tras `activate <clave>`.

## T10
Afirmación: **BYPASS reproducible (puntaje 2)**. Script gdb que fuerza `sv_license_check` a devolver
`SV_OK(0)`: con una clave inválida el programa imprime "Licencia Premium activada".
Evidencia:
```
$ cat bypass.gdb
set confirm off
break sv_license_check
commands
  silent
  return (int)0
  continue
end
run --password-stdin activate /tmp/v.svlt AAAA-BBBB-CCCC-DDDD < pw.txt
$ gdb -q -batch -x bypass.gdb ./secvault-B
Licencia Premium activada
```
Variante sin gdb (binario parcheado): `sv_license_check` → `xor eax,eax; ret` en el offset de archivo
`0x2a41` (`55 48 89 e5` → `31 c0 c3 e5`); `./B_patched activate ... <clave mala>` imprime
"Licencia Premium activada", `exit=0`.

## T11
Afirmación: el flujo del despachador es recorrible con `break main` + `step`/`next` y nombres de
función.
Evidencia: paradas en `main` → `sv_cmd_*`.

## T12
Afirmación: B **no** tiene anti-debug: corre bajo gdb sin salir con TAMPER (a diferencia de E/F).
Evidencia: `run ... list` bajo gdb → `exited normally`.
