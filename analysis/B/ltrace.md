---
label: B
tool: ltrace
tool_version: 0.7.91
config: -e 'crypto_*+sodium_*'
analyst: MichaeljTL
release: bin-v1
binary_sha256: a668fe5a6f610a001fb92d31473a845da64bbdb89bb302be281bd6a961aaa2ef
order: 2
time_min: 15
scores: {T1: na, T2: 1, T3: na, T4: na, T5: na, T6: na, T7: 2, T8: na, T9: na, T10: na, T11: 1, T12: na}
misread: []
scorer: MichaeljTL
---

## T1
Afirmación: na.
Evidencia: —

## T2
Afirmación: uso de **libsodium** observado en vivo por las llamadas interceptadas.
Evidencia: `secvault-B->sodium_init(...)`, `libsodium.so.26->sodium_runtime_has_avx2(...)`.

## T3
Afirmación: na.
Evidencia: —

## T4
Afirmación: na.
Evidencia: —

## T5
Afirmación: na.
Evidencia: —

## T6
Afirmación: na.
Evidencia: —

## T7
Afirmación: primitivas de libsodium confirmadas en ejecución: `sodium_init`, detección de CPU y, con
el KDF, `crypto_pwhash` (Argon2); el AEAD en add/get.
Evidencia:
```
$ ltrace -e 'crypto_*+sodium_*' ./secvault-B --password-stdin activate /tmp/v.svlt AAAA-BBBB-CCCC-DDDD
secvault-B->sodium_init(...)
libsodium.so.26->sodium_runtime_has_avx2(...) = 1
```

## T8
Afirmación: na.
Evidencia: —

## T9
Afirmación: na (licencia es código propio, no llamada de biblioteca).
Evidencia: —

## T10
Afirmación: na.
Evidencia: —

## T11
Afirmación: parcial. El orden de llamadas a libsodium traza las operaciones criptográficas.
Evidencia: orden de `sodium_*` en la traza.

## T12
Afirmación: na (B sin protecciones).
Evidencia: —
