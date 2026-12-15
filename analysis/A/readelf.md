---
label: A
tool: readelf
tool_version: 2.47.50.20261120
config: -h -d -S -l --dyn-syms
analyst: MichaeljTL
release: bin-v1
binary_sha256: 989209af21e1d58be5c84a94135d89e21e59be1d4fdfbcd331f53b9645f0b082
order: 1
time_min: 20
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: tipo `DYN` (PIE), x86-64, enlazado dinámico; 30 secciones sin `.symtab` ni secciones
`.debug_*` (stripped, sin DWARF). `GNU_STACK` con permisos `RW` → pila no ejecutable (NX). `GNU_RELRO`
presente pero sin `BIND_NOW` → RELRO parcial. `FLAGS_1` indica PIE.
Evidencia:
```
$ readelf -h secvault-A | grep -E 'Class|Type|Machine'
  Class:  ELF64
  Type:   DYN (Position-Independent Executable file)
  Machine: Advanced Micro Devices X86-64
$ readelf -lW secvault-A | grep -E 'GNU_STACK|GNU_RELRO'
  GNU_STACK ... RW  0x10
  GNU_RELRO ... R   0x1
$ readelf -SW secvault-A | awk '{print $2}' | grep -E '^\.(symtab|debug)'   # (sin salida: stripped)
```

## T2
Afirmación: las dos bibliotecas dinámicas son `libsodium.so.26` y `libc.so.6`.
Evidencia:
```
$ readelf -d secvault-A | grep NEEDED
 0x...01 (NEEDED)  Shared library: [libsodium.so.26]
 0x...01 (NEEDED)  Shared library: [libc.so.6]
```

## T3
Afirmación: no se recuperó nada con esta herramienta (readelf no extrae cadenas de usuario).
Evidencia: —

## T4
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T5
Afirmación: la tabla de símbolos dinámicos solo contiene funciones **importadas**; no hay símbolos de
funciones propias (binario stripped), así que no se identifican funciones propias ni su propósito.
Evidencia:
```
$ readelf --dyn-syms -W secvault-A | awk '$4=="FUNC"{print $8}' | grep -v GLIBC | head
crypto_aead_xchacha20poly1305_ietf_decrypt
crypto_aead_xchacha20poly1305_ietf_encrypt
crypto_pwhash
randombytes_buf
sodium_malloc
...
```

## T6
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T7
Afirmación: por los símbolos importados de libsodium se identifican las primitivas: KDF
`crypto_pwhash` (Argon2 en libsodium) y cifrado autenticado `crypto_aead_xchacha20poly1305_ietf`
(encrypt/decrypt), además de `randombytes_buf`.
Evidencia:
```
$ readelf --dyn-syms -W secvault-A | grep -iE 'pwhash|aead|randombytes'
  crypto_pwhash
  crypto_aead_xchacha20poly1305_ietf_encrypt
  crypto_aead_xchacha20poly1305_ietf_decrypt
  randombytes_buf
```

## T8
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T9
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T10
Afirmación: no se recuperó nada con esta herramienta (por su naturaleza, readelf no ejecuta el binario).
Evidencia: —

## T11
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T12
Afirmación: las secciones ELF son normales (`.text`, `.rodata`, `.data`, etc.) sin indicios de
empaquetado; las protecciones de L4 (anti-debug, integridad) no son observables con readelf.
Evidencia:
```
$ readelf -SW secvault-A | awk '{print $2}' | grep '^\.' | tr '\n' ' '
.init .plt .plt.got .text .fini .rodata .eh_frame_hdr .eh_frame ... .data .bss .comment .shstrtab
```
