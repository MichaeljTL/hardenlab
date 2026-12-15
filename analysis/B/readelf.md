---
label: B
tool: readelf
tool_version: 2.47.50.20261120
config: -h -d -S -l --dyn-syms --debug-dump=info
analyst: MichaeljTL
release: bin-v1
binary_sha256: a668fe5a6f610a001fb92d31473a845da64bbdb89bb302be281bd6a961aaa2ef
order: 2
time_min: 25
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: tipo `DYN` (PIE), x86-64, enlazado dinámico; **conserva `.symtab` y secciones
`.debug_*`** (no stripped, con DWARF). NX por `GNU_STACK` y RELRO parcial, igual que los demás.
Evidencia:
```
$ readelf -SW secvault-B | awk '{print $2}' | grep -E '^\.(symtab|debug)'
.debug_aranges .debug_info .debug_abbrev .debug_line .debug_str .debug_line_str .debug_rnglists .symtab
```

## T2
Afirmación: bibliotecas `libsodium.so.26` y `libc.so.6`.
Evidencia:
```
$ readelf -d secvault-B | grep NEEDED
 (NEEDED)  Shared library: [libsodium.so.26]
 (NEEDED)  Shared library: [libc.so.6]
```

## T3
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T4
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T5
Afirmación: `.symtab` lista las funciones propias con su nombre: `main`, `sv_vault_new/add/find/
remove/free/capacity`, `sv_storage_create/load/save`, `sv_license_check/activate`, `sv_pwgen`,
`sv_derive_key`, `sv_read_secret`, `sv_harden_init`, `sv_integrity_ok`, `SV_STR`, entre otras.
Evidencia:
```
$ readelf -sW secvault-B | awk '$4=="FUNC"{print $8}' | grep '^sv_\|^SV_\|^main$' | sort -u | head
SV_STR
main
sv_derive_key
sv_harden_init
sv_integrity_ok
sv_license_activate
sv_pwgen
sv_storage_load
sv_vault_add
...
```

## T6
Afirmación: el DWARF (`--debug-dump=info`) define las estructuras propias por nombre: `sv_vault`,
`sv_entry`, `sv_cli`, `sv_session` (y los tipos `sv_status`, `sv_str_id`). Sus campos y tamaños están
en el volcado completo.
Evidencia:
```
$ readelf --debug-dump=info secvault-B | grep -oE 'DW_AT_name.*: (sv_[a-z_]+)' | sed 's/.*: //' | sort -u
sv_cli
sv_entry
sv_session
sv_status
sv_str_id
sv_vault
...
```

## T7
Afirmación: por los símbolos dinámicos se identifican KDF `crypto_pwhash` (Argon2) y cifrado AEAD
`crypto_aead_xchacha20poly1305_ietf`.
Evidencia:
```
$ readelf --dyn-syms -W secvault-B | grep -iE 'pwhash|aead'
crypto_pwhash
crypto_aead_xchacha20poly1305_ietf_encrypt
crypto_aead_xchacha20poly1305_ietf_decrypt
```

## T8
Afirmación: parcial. El DWARF incluye `sv_entry`/`sv_vault`, de donde se obtiene la estructura en
memoria; el formato en disco se infiere, pero readelf no muestra la serialización del archivo.
Evidencia: mismo volcado DWARF de T6.

## T9
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T10
Afirmación: no se recuperó nada con esta herramienta (no ejecuta el binario).
Evidencia: —

## T11
Afirmación: parcial. Los símbolos nombran `main` y las funciones del despachador, lo que orienta el
flujo, pero readelf no muestra las decisiones del código.
Evidencia: lista de símbolos de T5 (`main`, `sv_*`).

## T12
Afirmación: secciones ELF normales, sin empaquetado; sin protecciones L4 observables (este binario no
las trae).
Evidencia: `readelf -SW` lista `.text`, `.rodata`, `.data`, `.debug_*`, etc.
