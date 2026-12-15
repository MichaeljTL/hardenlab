---
label: E
tool: ghidra
tool_version: 12.2
config: analyzeHeadless + postScript Java (DecompInterface, Memory.findBytes, xrefs)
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
Afirmación: Ghidra analiza el estático E en ~82 s. ELF64 x86-64 EXEC, **estático y stripped**:
funciones `FUN_*`.
Evidencia: `REPORT: Analysis succeeded ... (secvault-E)`, duración ~82 s medida.

## T2
Afirmación: sin imports dinámicos (estático).
Evidencia: sin PLT externo con nombres.

## T3
Afirmación: **cadenas de usuario no hallables** en memoria (cifradas): Ghidra no localiza los mensajes
del CLI.
Evidencia:
```
(no hallada en memoria: Licencia Premium)
(no hallada en memoria: Clave de licencia)
```

## T4
Afirmación: parcial. El magic `SVLT` y las cadenas de protección sí están; los datos de usuario no.
Evidencia: ausencia de cadenas de licencia en T3.

## T5
Afirmación: no se recupera el propósito (stripped, `FUN_*`).
Evidencia: árbol de funciones sin símbolos propios.

## T6
Afirmación: no se recupera (sin DWARF).
Evidencia: `getAllStructures()` sin tipos `sv_*`.

## T7
Afirmación: no se recupera por imports (estático) ni por cadenas (cifradas).
Evidencia: sin PLT externo; cadenas ausentes (T3).

## T8
Afirmación: no se recupera.
Evidencia: —

## T9
Afirmación: no recuperado. Como en D, el anclaje por cadena es imposible (cadenas cifradas, T3);
aislar la licencia requeriría flujo manual desde `entry`, además sorteando el anti-debug (T12).
Evidencia:
```
######## FUNCIONES QUE REFERENCIAN CADENAS DE LICENCIA: 0
```

## T10
Afirmación: `na`/pendiente (dinámico, #17; el anti-debug complica la depuración).
Evidencia: —

## T11
Afirmación: no se recupera directamente (sin nombres ni cadenas que anclen el despachador).
Evidencia: funciones `FUN_*`.

## T12
Afirmación: combina **ofuscación de cadenas + anti-debug + verificación de integridad**: Ghidra no
halla cadenas de usuario (T3) pero sí existen `/proc/self/status`, `TracerPid:` y el magic
`HRDN-INTEGRITY` (ver `strings.md`), señal de comprobación de `TracerPid` y de checksum de `.text`.
No está empaquetado (tiene tabla de secciones). La neutralización se hace en dinámico/parcheo (#17).
Evidencia: cadenas de protección presentes (ver `analysis/E/strings.md` T12); binario no empaquetado.
