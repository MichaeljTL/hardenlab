---
label: E
tool: radare2
tool_version: 6.0.5
config: iI/iS/ii/izz sin análisis (aaa excede el presupuesto en estático)
analyst: MichaeljTL
release: bin-v2
binary_sha256: fdd9156ac83853c6f453d6fda23be126fd2f1e70ba968b9e1b6e5b8ffe945a00
order: 5
time_min: 25
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: ELF64, `pic=false`, `static=true`, `stripped=true`; 26 secciones. `aaa` no es viable en
el presupuesto de tiempo (estático ~1 MB).
Evidencia:
```
$ r2 -qc 'iI~bits,pic,static,stripped' secvault-E
bits 64 / pic false / static true / stripped true
$ r2 -qc 'iSq' secvault-E | grep -c .      # => 26
```

## T2
Afirmación: sin imports dinámicos (estático).
Evidencia: `r2 -qc 'ii~FUNC' secvault-E | wc -l` → `0`.

## T3
Afirmación: cadenas de usuario **no** recuperables (`izz` no muestra mensajes del CLI; cifradas).
Evidencia: `r2 -qc 'izz~Premium,licencia' secvault-E` → sin salida.

## T4
Afirmación: parcial. Magic `SVLT` visible.
Evidencia: `r2 -qc 'izz~SVLT' secvault-E` → `SVLT`.

## T5
Afirmación: no se recupera (stripped, sin análisis completo).
Evidencia: `ii~FUNC` = 0; sin símbolos propios.

## T6
Afirmación: no se recupera.
Evidencia: —

## T7
Afirmación: no se recupera (ni imports ni nombres como cadena).
Evidencia: `izz~pwhash,xchacha` sin salida.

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
Afirmación: `izz` revela las cadenas de la maquinaria de protección: `SVLT` y **`TracerPid:`**
(anti-debug). Indica protección anti-debug; r2 estático no la neutraliza (sería parcheo/dinámico, #17).
Evidencia:
```
$ r2 -qc 'izz~TracerPid,SVLT' secvault-E
... SVLT
... TracerPid:
```
