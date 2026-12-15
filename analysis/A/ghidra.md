---
label: A
tool: ghidra
tool_version: 12.2
config: analyzeHeadless + postScript Java (DecompInterface, Memory.findBytes, xrefs)
analyst: MichaeljTL
release: bin-v1
binary_sha256: 989209af21e1d58be5c84a94135d89e21e59be1d4fdfbcd331f53b9645f0b082
order: 1
time_min: 30
scores: {T1: 1, T2: 2, T3: 2, T4: 1, T5: 0, T6: 0, T7: 2, T8: 0, T9: 0, T10: 0, T11: 0, T12: 1}
misread: []
scorer: MichaeljTL
---

## T1
Afirmación: Ghidra importa y analiza A en ~18 s; ELF64 x86-64 PIE. **Stripped**: no hay DWARF, las
funciones propias quedan como `FUN_00xxxxxx` (base de imagen 0x100000).
Evidencia: `REPORT: Analysis succeeded ...`; funciones sin nombre en el árbol.

## T2
Afirmación: imports resueltos de `libsodium` y `libc`.
Evidencia: PLT con símbolos `crypto_*`/`sodium_*` (ver T7).

## T3
Afirmación: mensajes del CLI en claro, localizados en memoria por Ghidra.
Evidencia:
```
(cadena 'Licencia Premium' @ 00105131)
(cadena 'Clave de licencia' @ 00105172)
```

## T4
Afirmación: parcial. Mensajes de licencia localizados; el formato de la clave no es cadena.
Evidencia: salida de T3.

## T5
Afirmación: no se recupera el propósito: stripped, funciones `FUN_*` sin nombre.
Evidencia: árbol de funciones sin símbolos propios.

## T6
Afirmación: no se recupera (sin DWARF; el DataTypeManager no trae structs `sv_*`).
Evidencia: `getAllStructures()` no devuelve tipos `sv_*` (a diferencia de B).

## T7
Afirmación: KDF `crypto_pwhash` (Argon2) y AEAD `crypto_aead_xchacha20poly1305_ietf_*`, por los
imports dinámicos.
Evidencia: imports resueltos por Ghidra (coinciden con `readelf --dyn-syms`, #15).

## T8
Afirmación: no se recupera (sin structs ni nombres).
Evidencia: —

## T9
Afirmación: no recuperado por el flujo headless. Las cadenas de licencia existen (T3), pero el
`getReferencesTo` automático devolvió 0 funciones: en este binario las cadenas se alcanzan vía
tabla de punteros, así que aislar la rutina de licencia exige navegación manual («References to» →
función contenedora) en la GUI, no capturada aquí como texto.
Evidencia:
```
######## FUNCIONES QUE REFERENCIAN CADENAS DE LICENCIA: 0
```

## T10
Afirmación: `na`/pendiente. El bypass es dinámico (#17); en estático requeriría primero localizar la
función (ver T9).
Evidencia: —

## T11
Afirmación: no se recupera directamente: sin nombres, el despachador no es legible sin trabajo manual.
Evidencia: funciones `FUN_*`.

## T12
Afirmación: sin protecciones en A (no empaquetado; sin rutina anti-debug/integridad observable).
Evidencia: secciones ELF normales; análisis sin señales de empaquetador.
