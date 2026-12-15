---
label: F
tool: radare2
tool_version: 6.0.5
config: iI/iS/ii/izz sobre el empaquetado
analyst: MichaeljTL
release: bin-v2
binary_sha256: 564bc9e4e37872617ef367fb8bebb0088288140b9a8e2654dad1f8f1027257f6
order: 6
time_min: 20
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: ELF64, `static=true`, `stripped=true`, y **0 secciones** (`iS`): empaquetado. r2 sobre el
original solo ve el stub.
Evidencia:
```
$ r2 -qc 'iI~bits,static,stripped' secvault-F     # 64 / static true / stripped true
$ r2 -qc 'iSq' secvault-F | grep -c .              # => 0
```

## T2
Afirmación: no se recupera (empaquetado/estático).
Evidencia: `r2 -qc 'ii~FUNC' secvault-F | wc -l` → `0`.

## T3
Afirmación: cadenas de usuario no recuperables; `izz` solo muestra el stub UPX y el magic.
Evidencia:
```
$ r2 -qc 'izz~UPX,SVLT,Premium' secvault-F
UPX!   UPX!u   SVLT   SVLTf
```

## T4
Afirmación: parcial. Magic `SVLT` visible; datos de usuario no.
Evidencia: salida de T3.

## T5
Afirmación: no se recupera (0 secciones, 0 símbolos).
Evidencia: `iSq` = 0.

## T6
Afirmación: no se recupera.
Evidencia: —

## T7
Afirmación: no se recupera.
Evidencia: —

## T8
Afirmación: parcial. Solo el magic `SVLT`.
Evidencia: salida de T3.

## T9
Afirmación: no se recupera.
Evidencia: —

## T10
Afirmación: `na` — bypass dinámico (#17).
Evidencia: —

## T11
Afirmación: no se recupera (todo el cuerpo es payload comprimido hasta desempacar).
Evidencia: 0 secciones (T1).

## T12
Afirmación: **empaquetado UPX detectado**: `izz` recupera el magic `UPX!` del stub; `iS` muestra 0
secciones. Para analizar con r2 habría que desempacar primero (`upx -d`), tras lo cual el binario
interno es un estático stripped equivalente a E.
Evidencia:
```
$ r2 -qc 'izz~UPX' secvault-F
... UPX!
... UPX!u
```
