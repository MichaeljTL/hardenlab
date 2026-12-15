---
label: C
tool: radare2
tool_version: 6.0.5
config: ii/il/izz sin análisis (aaa excede el presupuesto de tiempo en estático)
analyst: MichaeljTL
release: bin-v1
binary_sha256: cbe9fa39d3e6bfb74d7c32be6b231d00b3b94d7721d16a3749be98f2a60c74e3
order: 3
time_min: 30
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: ELF64 x86-64, EXEC (no PIE), **estático y stripped**. Nota de método: `aaa` sobre el
estático (toda la libc, ~1 MB) excede el tope de tiempo (> 240 s), así que no se analizó a fondo;
se usan comandos que no requieren análisis (`ii`, `il`, `izz`, `iS`).
Evidencia:
```
$ r2 -qc 'iI~bintype,bits,pic,static,stripped' secvault-C
# ELF, 64, pic=false, static=true, stripped=true
```

## T2
Afirmación: no hay imports dinámicos (estático): las bibliotecas están embebidas, r2 no las nombra.
Evidencia:
```
$ r2 -qc 'ii~FUNC' secvault-C | wc -l     # => 0
```

## T3
Afirmación: comandos y mensajes del CLI **en claro** (este binario no cifra cadenas).
Evidencia:
```
$ r2 -qc 'izz~Premium,licencia,bóveda' secvault-C
0x004ad135 ... Licencia Premium activada
0x004ad176 ... Clave de licencia inválida
0x004af5e0 ... La bóveda está llena (10 entradas sin licencia, 128 con Premium)
```

## T4
Afirmación: parcial. Magic `SVLT` (en `.text`) y mensajes; el formato de la clave no es cadena.
Evidencia:
```
$ r2 -qc 'izz~SVLT' secvault-C
0x00403177 ... SVLT
```

## T5
Afirmación: no se recupera. Stripped y sin análisis completo; sin nombres de función propios.
Evidencia: `r2 -qc 'is~FUNC' secvault-C` → sin símbolos de función propios.

## T6
Afirmación: no se recupera (sin tipos/DWARF).
Evidencia: —

## T7
Afirmación: no se recupera por imports (estático: `ii` vacío); los nombres de las primitivas no
aparecen como cadenas (a diferencia de la versión dinámica, aquí no se listan).
Evidencia: `r2 -qc 'izz~pwhash,xchacha' secvault-C` → sin salida.

## T8
Afirmación: parcial. Solo el magic `SVLT` orienta el formato.
Evidencia: salida de T4.

## T9
Afirmación: no se recupera con r2 en el presupuesto de tiempo: sin nombres y sin `aaa` viable, no se
aísla la rutina de licencia.
Evidencia: límite de T1 (análisis completo > 240 s).

## T10
Afirmación: `na` — bypass dinámico (#17).
Evidencia: —

## T11
Afirmación: no se recupera (sin análisis ni nombres).
Evidencia: —

## T12
Afirmación: sin protecciones observables con r2 (estático normal, no empaquetado); las cadenas en
claro indican que **no** hay ofuscación de cadenas en este binario.
Evidencia: `iS` secciones normales; `izz` recupera mensajes (T3).
