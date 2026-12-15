---
label: A
tool: strings
tool_version: 2.47.50.20261120
config: -a
analyst: MichaeljTL
release: bin-v1
binary_sha256: 989209af21e1d58be5c84a94135d89e21e59be1d4fdfbcd331f53b9645f0b082
order: 1
time_min: 15
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: no se recuperó nada relevante con esta herramienta (strings no da formato/arquitectura).
Evidencia: —

## T2
Afirmación: aparece el nombre de la biblioteca `libsodium.so.26`.
Evidencia:
```
$ strings -a secvault-A | grep -i sodium
libsodium.so.26
sodium_init
sodium_malloc
...
```

## T3
Afirmación: se recuperan en claro los 8 comandos (`init`, `add`, `get`, `list`, `rm`, `gen`,
`activate`, `--version`), las opciones (`--gen`, `--no-symbols`, `--password-stdin`) y los mensajes de
usuario (p. ej. `secvault 1.0`, `Uso: secvault ...`, `Licencia Premium activada`, `El sitio no existe`).
Evidencia:
```
$ strings -a secvault-A | grep -E 'Uso: secvault|--password-stdin|Licencia Premium'
Uso: secvault [--password-stdin] <comando> [argumentos]
  add <archivo> <sitio> <usuario> [--gen <N>] [--no-symbols]
  get <archivo> <sitio>
  rm <archivo> <sitio>
Licencia Premium activada
```

## T4
Afirmación: parcial. Se recupera el magic del formato `SVLT` y el patrón de archivo temporal
`%s.%s.tmp`. No se observa el formato de la clave de licencia (`XXXX-XXXX-...`) ni rutas tipo `/proc`.
Evidencia:
```
$ strings -a secvault-A | grep -E 'SVLT|\.tmp'
SVLT
%s.%s.tmp
```

## T5
Afirmación: no se recuperó nada con esta herramienta (strings no identifica funciones propias).
Evidencia: —

## T6
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T7
Afirmación: los nombres de las primitivas de libsodium aparecen como cadenas: `crypto_pwhash` (KDF) y
`crypto_aead_xchacha20poly1305_ietf_encrypt/decrypt` (cifrado AEAD).
Evidencia:
```
$ strings -a secvault-A | grep -iE 'pwhash|aead'
crypto_aead_xchacha20poly1305_ietf_decrypt
crypto_aead_xchacha20poly1305_ietf_encrypt
crypto_pwhash
```

## T8
Afirmación: parcial. Se ve el magic `SVLT` y formatos de impresión (`%s\t%s\t%ld`), pero strings no
revela el orden ni los tamaños de los campos de la cabecera.
Evidencia:
```
$ strings -a secvault-A | grep -E 'SVLT|%s'
SVLT
%s	%s	%ld
```

## T9
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T10
Afirmación: no se recuperó nada con esta herramienta (por su naturaleza, strings no ejecuta el binario).
Evidencia: —

## T11
Afirmación: no se recuperó nada con esta herramienta (strings no da flujo de ejecución).
Evidencia: —

## T12
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —
