---
label: C
tool: ghidra
tool_version: 12.2
config: analyzeHeadless + postScript Java (DecompInterface, Memory.findBytes, xrefs)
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
Afirmación: Ghidra analiza el estático C en ~81 s (viable, a diferencia de `aaa` de r2). ELF64
x86-64 EXEC, **estático y stripped**: funciones `FUN_*` sin nombre, mezcladas con la libc embebida.
Evidencia: `REPORT: Analysis succeeded ... (secvault-C)`, duración ~81 s medida.

## T2
Afirmación: no hay imports dinámicos (estático); la libc está enlazada dentro.
Evidencia: sin tabla de imports PLT con nombres externos.

## T3
Afirmación: mensajes del CLI en claro, localizados en memoria.
Evidencia:
```
(cadena 'Licencia Premium' @ 004ad135)
(cadena 'Clave de licencia' @ 004ad176)
```

## T4
Afirmación: parcial. Mensajes localizados; formato de clave no es cadena.
Evidencia: salida de T3.

## T5
Afirmación: no se recupera el propósito (stripped, `FUN_*`).
Evidencia: árbol de funciones sin símbolos propios.

## T6
Afirmación: no se recupera (sin DWARF).
Evidencia: `getAllStructures()` sin tipos `sv_*`.

## T7
Afirmación: no se recupera por imports (estático). El código de libsodium está inlineado/enlazado sin
etiquetas; identificar las primitivas exigiría reconocer sus constantes manualmente.
Evidencia: sin PLT externo; nombres de cripto ausentes como cadena.

## T8
Afirmación: no se recupera (sin structs ni nombres).
Evidencia: —

## T9
Afirmación: no recuperado por el flujo headless. Cadenas presentes (T3) pero `getReferencesTo`
devolvió 0; como en A, localizar la rutina de licencia exige navegación manual en la GUI.
Evidencia:
```
######## FUNCIONES QUE REFERENCIAN CADENAS DE LICENCIA: 0
```

## T10
Afirmación: `na`/pendiente (dinámico, #17).
Evidencia: —

## T11
Afirmación: no se recupera directamente (sin nombres).
Evidencia: funciones `FUN_*`.

## T12
Afirmación: sin protecciones observables (no empaquetado); las cadenas en claro confirman que C **no**
ofusca cadenas.
Evidencia: cadenas recuperadas en T3; análisis sin señales de empaquetador.
