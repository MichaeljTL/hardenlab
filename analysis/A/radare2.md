---
label: A
tool: radare2
tool_version: 6.0.5
config: aaa (análisis completo); ii/il/izz sin análisis
analyst: MichaeljTL
release: bin-v1
binary_sha256: 989209af21e1d58be5c84a94135d89e21e59be1d4fdfbcd331f53b9645f0b082
order: 1
time_min: 30
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: ELF64 x86-64, DYN (PIE), enlazado dinámico, **stripped** (sin DWARF): `aaa` nombra
71 funciones pero ninguna propia (todas `fcn.`/`sym.imp`).
Evidencia:
```
$ r2 -qc 'aaa; afl~?' secvault-A      # => 71
$ r2 -qc 'aaa; afl' secvault-A | grep -icE 'sv_|dbg\.'   # => 0
```

## T2
Afirmación: depende de `libsodium.so.26` y `libc.so.6`.
Evidencia:
```
$ r2 -qc 'il' secvault-A
libsodium.so.26
libc.so.6
```

## T3
Afirmación: parcial. `izz` recupera mensajes del CLI en claro (no cifrados).
Evidencia:
```
$ r2 -qc 'izz~Premium,licencia' secvault-A
0x00005131 ... Licencia Premium activada
0x00005172 ... Clave de licencia inválida
```

## T4
Afirmación: parcial. Se recuperan mensajes de licencia; el formato de la clave no es visible como
cadena.
Evidencia: misma salida de T3.

## T5
Afirmación: no se recupera. Al estar stripped, las 71 funciones carecen de nombre y propósito
(`fcn.XXXX`); no se distinguen las propias de las de la libc.
Evidencia: `r2 -qc 'aaa; afl' secvault-A | grep -icE 'sv_|dbg\.'` → `0`.

## T6
Afirmación: no se recupera (sin tipos/DWARF; `t` vacío).
Evidencia: —

## T7
Afirmación: KDF **Argon2** (`crypto_pwhash`) y cifrado AEAD
**XChaCha20-Poly1305** (`crypto_aead_xchacha20poly1305_ietf_*`), por los imports.
Evidencia:
```
$ r2 -qc 'ii' secvault-A | grep -iE 'pwhash|xchacha|sodium'
crypto_pwhash
crypto_aead_xchacha20poly1305_ietf_encrypt
crypto_aead_xchacha20poly1305_ietf_decrypt
sodium_memcmp ...
```

## T8
Afirmación: no se recupera (sin símbolos ni tipos que describan la cabecera del archivo).
Evidencia: —

## T9
Afirmación: no se recupera con r2 en este binario: sin nombres de función y sin decompilador
(`pdg` ausente; solo `pdc`), no se aísla la rutina de licencia entre las 71 funciones.
Evidencia: `pd?~pdg` vacío; `afl` sin nombres (T5).

## T10
Afirmación: `na` — el bypass es dinámico (ver rol 5, #17); r2 en estático no lo demuestra.
Evidencia: —

## T11
Afirmación: parcial. `aaa` reconstruye el grafo de llamadas (`agC`), pero sin nombres las
decisiones del despachador no son legibles directamente.
Evidencia: `r2 -qc 'aaa; afl~?' secvault-A` → `71` funciones en el grafo, todas `fcn.`.

## T12
Afirmación: sin protecciones observables en A (binario dinámico, no empaquetado); sin anti-debug ni
integridad visibles con r2.
Evidencia: `iS` lista secciones ELF normales; sin segmento comprimido.
