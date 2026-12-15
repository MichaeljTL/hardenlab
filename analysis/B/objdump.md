---
label: B
tool: objdump
tool_version: 2.47.50.20261120
config: -f -h -t -d --dwarf=info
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
Afirmación: `elf64-x86-64`, `i386:x86-64`, flags `HAS_SYMS, DYNAMIC, D_PAGED`.
Evidencia:
```
$ objdump -f secvault-B
architecture: i386:x86-64, flags 0x00000150: HAS_SYMS, DYNAMIC, D_PAGED
```

## T2
Afirmación: flag `DYNAMIC`; no nombra bibliotecas (ver readelf -d).
Evidencia: salida de T1.

## T3
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T4
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T5
Afirmación: `objdump -t` lista 112 símbolos de función, incluidas todas las funciones propias
(`main`, `sv_vault_*`, `sv_storage_*`, `sv_license_*`, `sv_pwgen`, `sv_derive_key`, `SV_STR`, ...).
Evidencia:
```
$ objdump -t secvault-B | grep ' F ' | awk '{print $NF}' | grep '^sv_\|^main$' | head
sv_harden_init
sv_vault_add
sv_license_activate
sv_storage_load
sv_vault_new
main
...
$ objdump -t secvault-B | grep -c ' F '
112
```

## T6
Afirmación: con `--dwarf=info` se obtienen los tipos; aparecen los `structure_type` del programa
además de los de la libc.
Evidencia: `objdump --dwarf=info secvault-B` incluye entradas `DW_TAG_structure_type` con
`DW_AT_name` (ver readelf --debug-dump=info para `sv_vault`/`sv_entry`).

## T7
Afirmación: el desensamblado muestra llamadas a `crypto_pwhash@plt`,
`crypto_aead_xchacha20poly1305_ietf_encrypt/decrypt@plt`, `sodium_memcmp@plt`.
Evidencia:
```
$ objdump -d secvault-B | grep -oE 'call.*<(crypto_[a-z0-9_]+|sodium_[a-z_]+)@plt>' | sort -u | head
call ... <crypto_pwhash@plt>
call ... <crypto_aead_xchacha20poly1305_ietf_encrypt@plt>
```

## T8
Afirmación: no se recuperó nada directo con esta herramienta (ver DWARF/estructuras).
Evidencia: —

## T9
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T10
Afirmación: no se recuperó nada con esta herramienta (no ejecuta el binario).
Evidencia: —

## T11
Afirmación: con los símbolos, `objdump -d` permite ubicar `main` y seguir las llamadas a cada
`sv_cmd_*`/subrutina; el despachador es legible al tener nombres de función.
Evidencia: `objdump -d secvault-B` desensambla `main` y las funciones `sv_*` con nombre.

## T12
Afirmación: `objdump -h` muestra secciones normales, sin empaquetado.
Evidencia: salida de `objdump -h secvault-B`.
