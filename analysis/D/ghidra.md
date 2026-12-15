---
label: D
tool: ghidra
tool_version: 12.2
config: analyzeHeadless + postScript Java (DecompInterface, Memory.findBytes, xrefs)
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
Afirmación: Ghidra analiza el estático D en ~80 s. ELF64 x86-64 EXEC, **estático y stripped**:
funciones `FUN_*`.
Evidencia: `REPORT: Analysis succeeded ... (secvault-D)`, duración ~80 s medida.

## T2
Afirmación: sin imports dinámicos (estático).
Evidencia: sin PLT externo con nombres.

## T3
Afirmación: **hallazgo clave (hardening máximo del rol estático)**: Ghidra **no encuentra en memoria**
ninguna de las cadenas del CLI; están cifradas y se descifran en tiempo de ejecución.
Evidencia:
```
(no hallada en memoria: Licencia Premium)
(no hallada en memoria: Clave de licencia)
(no hallada en memoria: Licencia requerida)
```

## T4
Afirmación: parcial. Solo el magic `SVLT` (no es cadena de usuario) seguiría presente; los datos
sensibles no están en claro en memoria estática.
Evidencia: ausencia de cadenas en T3.

## T5
Afirmación: no se recupera (stripped, `FUN_*`).
Evidencia: árbol sin símbolos propios.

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
Afirmación: no recuperado. A diferencia de A/C, aquí el anclaje por cadena es **imposible** (las
cadenas no existen en claro, T3); localizar la licencia requeriría análisis de flujo desde `entry`
de forma íntegramente manual.
Evidencia:
```
######## FUNCIONES QUE REFERENCIAN CADENAS DE LICENCIA: 0
```

## T10
Afirmación: `na`/pendiente (dinámico, #17).
Evidencia: —

## T11
Afirmación: no se recupera directamente (sin nombres ni cadenas que anclen el despachador).
Evidencia: funciones `FUN_*`.

## T12
Afirmación: se detecta **ofuscación de cadenas** (las cadenas no están en claro en memoria, T3), lo
que eleva mucho el coste del análisis estático. Ghidra no revela la técnica ni la neutraliza por sí
solo; la clave/XOR se recuperaría en dinámico (#17) o decompilando la rutina de descifrado.
Evidencia: contraste con C (cadenas presentes) vs D (ausentes).
