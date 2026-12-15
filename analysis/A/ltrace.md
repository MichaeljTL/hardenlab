---
label: A
tool: ltrace
tool_version: 0.7.91
config: -e 'crypto_*+sodium_*'
analyst: MichaeljTL
release: bin-v1
binary_sha256: 989209af21e1d58be5c84a94135d89e21e59be1d4fdfbcd331f53b9645f0b082
order: 1
time_min: 15
scores: {T1: na, T2: 1, T3: na, T4: na, T5: na, T6: na, T7: 2, T8: na, T9: na, T10: na, T11: 1, T12: na}
misread: []
scorer: MichaeljTL
---

## T1
Afirmación: na.
Evidencia: —

## T2
Afirmación: se observa el uso de **libsodium** en ejecución por las llamadas interceptadas en la PLT.
Evidencia: `secvault-A->sodium_init(...)`, `libsodium.so.26->sodium_runtime_has_avx2(...)`.

## T3
Afirmación: na.
Evidencia: —

## T4
Afirmación: na.
Evidencia: —

## T5
Afirmación: na (stripped; ltrace solo ve la frontera de biblioteca).
Evidencia: —

## T6
Afirmación: na.
Evidencia: —

## T7
Afirmación: se confirman en vivo las primitivas de libsodium: `sodium_init` y las de detección de
CPU; con el KDF del maestro se observa `crypto_pwhash` (Argon2) y, en add/get, el AEAD.
Evidencia:
```
$ ltrace -e 'crypto_*+sodium_*' ./secvault-A --password-stdin activate /tmp/vA.svlt AAAA-BBBB-CCCC-DDDD
secvault-A->sodium_init(...)
libsodium.so.26->sodium_runtime_has_avx2(...) = 1
```

## T8
Afirmación: na.
Evidencia: —

## T9
Afirmación: na (la validación de licencia es código propio, no una llamada de biblioteca).
Evidencia: —

## T10
Afirmación: na.
Evidencia: —

## T11
Afirmación: parcial. La secuencia de llamadas a libsodium traza el orden de las operaciones
criptográficas.
Evidencia: orden de `sodium_*` en la traza.

## T12
Afirmación: na (A no tiene protecciones; ltrace funciona por ser dinámico).
Evidencia: —
