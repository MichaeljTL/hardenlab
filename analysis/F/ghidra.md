---
label: F
tool: ghidra
tool_version: 12.2
config: analyzeHeadless sobre el binario desempacado (upx -d); postScript Java
analyst: MichaeljTL
release: bin-v2
binary_sha256: 564bc9e4e37872617ef367fb8bebb0088288140b9a8e2654dad1f8f1027257f6
order: 6
time_min: 30
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: Ghidra sobre el **original empaquetado** es improductivo (0 secciones, solo stub). Tras
`upx -d`, el binario interno tiene 27 secciones y Ghidra lo analiza en ~79 s: ELF64 x86-64 EXEC,
**estático y stripped** (`FUN_*`).
Evidencia:
```
$ readelf -h secvault-F   | grep 'Number of section'   # => 0  (empaquetado)
$ readelf -h F_unpacked   | grep 'Number of section'   # => 27 (desempacado)
$ # REPORT: Analysis succeeded ... (F_unpacked), ~79 s
```

## T2
Afirmación: sin imports dinámicos (estático).
Evidencia: sin PLT externo con nombres en el desempacado.

## T3
Afirmación: cadenas de usuario **no hallables** en memoria (cifradas), igual que E.
Evidencia:
```
(no hallada en memoria: Licencia Premium)
(no hallada en memoria: Clave de licencia)
```

## T4
Afirmación: parcial. Magic `SVLT` presente; datos de usuario no.
Evidencia: ausencia de cadenas de licencia (T3).

## T5
Afirmación: no se recupera el propósito (stripped, `FUN_*`).
Evidencia: árbol de funciones sin símbolos propios.

## T6
Afirmación: no se recupera (sin DWARF).
Evidencia: `getAllStructures()` sin tipos `sv_*`.

## T7
Afirmación: no se recupera (estático + cadenas cifradas).
Evidencia: sin PLT externo; cadenas ausentes (T3).

## T8
Afirmación: no se recupera.
Evidencia: —

## T9
Afirmación: no recuperado; anclaje por cadena imposible (cifradas). Como E, exigiría flujo manual y
sortear el anti-debug.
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
Afirmación: **cadena de protecciones apiladas**: UPX (externo) + ofuscación de cadenas + anti-debug.
Neutralización del empaquetado: `upx -d` (ver `strings.md`), que restaura 27 secciones. El binario
interno (compilado con **clang 21.1.8**) mantiene cadenas cifradas y la rutina anti-debug
(`TracerPid`=1), equivalente a E. La neutralización del anti-debug/cifrado es dinámica (#17).
Evidencia: `readelf -h` 0→27 secciones tras `upx -d`; `strings F_unpacked` → `TracerPid` y clang
(ver `analysis/F/strings.md` T12).
