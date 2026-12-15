---
label: D
tool: radare2
tool_version: 6.0.5
config: ii/il/izz sin análisis (aaa excede el presupuesto de tiempo en estático)
analyst: MichaeljTL
release: bin-v1
binary_sha256: e52eaf0e3823c73db42738056ff0bc4f43627835ac8db9b7a27d2db4b7045d32
order: 4
time_min: 30
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: ELF64 x86-64, EXEC (no PIE), **estático y stripped**. Igual que C, `aaa` excede el tope
de tiempo; se usan comandos sin análisis.
Evidencia:
```
$ r2 -qc 'iI~static,stripped' secvault-D
# static=true, stripped=true
```

## T2
Afirmación: sin imports dinámicos (estático).
Evidencia: `r2 -qc 'ii~FUNC' secvault-D | wc -l` → `0`.

## T3
Afirmación: **hallazgo clave**: los comandos y mensajes **no aparecen** con `izz` (cadenas
cifradas). Contrasta con C (mismo tipo de binario estático, pero allí sí salen).
Evidencia:
```
$ r2 -qc 'izz~Premium,licencia,bóveda' secvault-D
(sin salida)
```

## T4
Afirmación: parcial. Solo el magic `SVLT` (no es texto de usuario) sigue visible; el resto de datos
sensibles no se recupera.
Evidencia:
```
$ r2 -qc 'izz~SVLT' secvault-D
0x00403177 ... SVLT
```

## T5
Afirmación: no se recupera (stripped, sin análisis completo).
Evidencia: `r2 -qc 'is~FUNC' secvault-D` → sin símbolos propios.

## T6
Afirmación: no se recupera.
Evidencia: —

## T7
Afirmación: no se recupera (ni imports ni nombres como cadena).
Evidencia: `r2 -qc 'izz~pwhash,xchacha' secvault-D` → sin salida.

## T8
Afirmación: parcial. Solo el magic `SVLT`.
Evidencia: salida de T4.

## T9
Afirmación: no se recupera con r2.
Evidencia: límite de T1 + cadenas cifradas (T3).

## T10
Afirmación: `na` — bypass dinámico (#17).
Evidencia: —

## T11
Afirmación: no se recupera.
Evidencia: —

## T12
Afirmación: se detecta indicio de **ofuscación de cadenas**: `izz` no recupera ningún mensaje de
usuario (frente a C), aunque r2 por sí solo no describe la técnica (XOR, cifrado...). No se neutraliza
con r2 estático.
Evidencia: comparación C (T3 con salida) vs D (T3 sin salida).
