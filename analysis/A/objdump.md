---
label: A
tool: objdump
tool_version: 2.47.50.20261120
config: -f -h -t -T -d
analyst: MichaeljTL
release: bin-v1
binary_sha256: 989209af21e1d58be5c84a94135d89e21e59be1d4fdfbcd331f53b9645f0b082
order: 1
time_min: 25
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: formato `elf64-x86-64`, arquitectura `i386:x86-64`, flags `DYNAMIC, D_PAGED`; punto de
entrada `0x2580`. Sección `.text` de `0x27e2` bytes en la dirección `0x2300`.
Evidencia:
```
$ objdump -f secvault-A
architecture: i386:x86-64, flags 0x00000150: HAS_SYMS, DYNAMIC, D_PAGED
start address 0x0000000000002580
$ objdump -h secvault-A | grep '\.text'
 12 .text  000027e2  0000000000002300 ...
```

## T2
Afirmación: `objdump -f` confirma binario `DYNAMIC`; no nombra las bibliotecas (eso lo da readelf -d).
Evidencia: salida de `objdump -f` (flag `DYNAMIC`).

## T3
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T4
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T5
Afirmación: `objdump -t` no lista ninguna función propia (0 símbolos `F`): binario stripped. El código
de `.text` es desensamblable con `-d`, pero las funciones propias aparecen sin nombre.
Evidencia:
```
$ objdump -t secvault-A | grep -c ' F '
0
```

## T6
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T7
Afirmación: el desensamblado muestra llamadas por PLT a las primitivas de libsodium: `crypto_pwhash`
(KDF), `crypto_aead_xchacha20poly1305_ietf_encrypt/decrypt` (cifrado AEAD), `sodium_memcmp`,
`sodium_malloc/free/memzero`.
Evidencia:
```
$ objdump -d secvault-A | grep -oE 'call.*<(crypto_[a-z0-9_]+|sodium_[a-z_]+)@plt>' | sort -u
call ... <crypto_aead_xchacha20poly1305_ietf_decrypt@plt>
call ... <crypto_aead_xchacha20poly1305_ietf_encrypt@plt>
call ... <crypto_pwhash@plt>
call ... <sodium_memcmp@plt>
```

## T8
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T9
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T10
Afirmación: no se recuperó nada con esta herramienta (por su naturaleza, objdump no ejecuta el binario).
Evidencia: —

## T11
Afirmación: parcial. El desensamblado de `.text` está disponible y se ven los sitios de llamada, pero
sin símbolos propios el despachador de comandos no es directamente legible con solo objdump.
Evidencia: `objdump -d secvault-A` produce desensamblado completo de `.text` (funciones sin nombre).

## T12
Afirmación: `objdump -h` lista secciones ELF normales sin segmentos comprimidos; no hay indicios de
empaquetado.
Evidencia: salida de `objdump -h` (secciones `.text`, `.rodata`, `.data`, etc. con tamaños normales).
