---
label: B
tool: strings
tool_version: 2.47.50.20261120
config: -a
analyst: MichaeljTL
release: bin-v1
binary_sha256: a668fe5a6f610a001fb92d31473a845da64bbdb89bb302be281bd6a961aaa2ef
order: 2
time_min: 15
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: no se recuperó nada relevante con esta herramienta.
Evidencia: —

## T2
Afirmación: `libsodium.so.26` y, por tener depuración, nombres de cabeceras como
`crypto_pwhash.h` y `crypto_aead_xchacha20poly1305.h`.
Evidencia:
```
$ strings -a secvault-B | grep -iE 'libsodium|crypto_.*\.h'
libsodium.so.26
crypto_pwhash.h
crypto_aead_xchacha20poly1305.h
```

## T3
Afirmación: comandos y mensajes en claro, incluido el mensaje acentuado "Las contraseñas no
coinciden".
Evidencia:
```
$ strings -a secvault-B | grep -E 'Uso: secvault|Licencia Premium|El sitio no existe'
Uso: secvault [--password-stdin] <comando> [argumentos]
Licencia Premium activada
El sitio no existe
$ grep -ac "$(printf 'Las contrase\303\261as no coinciden')" secvault-B
1
```

## T4
Afirmación: parcial. Magic `SVLT`; no se observa el formato de la clave de licencia.
Evidencia:
```
$ strings -a secvault-B | grep SVLT
SVLT
```

## T5
Afirmación: al no estar stripped, `strings` muestra además nombres de archivos fuente del DWARF
(`main.c`, `vault.c`, etc.) y nombres de función, pero esto se aprovecha mejor con readelf/objdump.
Evidencia:
```
$ strings -a secvault-B | grep -E '\.c$' | head
main.c
vault.c
storage.c
```

## T6
Afirmación: no se recuperó nada directo con esta herramienta.
Evidencia: —

## T7
Afirmación: nombres de las primitivas: `crypto_pwhash`, `crypto_aead_xchacha20poly1305_ietf_*`.
Evidencia:
```
$ strings -a secvault-B | grep -iE 'pwhash|aead' | sort -u
crypto_aead_xchacha20poly1305_ietf_decrypt
crypto_aead_xchacha20poly1305_ietf_encrypt
crypto_pwhash
```

## T8
Afirmación: parcial. Magic `SVLT` y formatos de impresión; no el layout completo de la cabecera.
Evidencia: `strings -a secvault-B | grep SVLT` → `SVLT`.

## T9
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T10
Afirmación: no se recuperó nada con esta herramienta (no ejecuta el binario).
Evidencia: —

## T11
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T12
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —
