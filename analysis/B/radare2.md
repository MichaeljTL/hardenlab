---
label: B
tool: radare2
tool_version: 6.0.5
config: aaa (análisis completo); pdc (pseudo-C)
analyst: MichaeljTL
release: bin-v1
binary_sha256: a668fe5a6f610a001fb92d31473a845da64bbdb89bb302be281bd6a961aaa2ef
order: 2
time_min: 35
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: ELF64 x86-64, DYN (PIE), dinámico, **con DWARF y sin strip**: `aaa` nombra 111
funciones, muchas con el prefijo `dbg.` (símbolos de depuración).
Evidencia:
```
$ r2 -qc 'aaa; afl~?' secvault-B            # => 111
$ r2 -qc 'aaa; afl' secvault-B | grep -i licen
0x00002ac3  dbg.sv_license_activate
0x00002a41  dbg.sv_license_check
```

## T2
Afirmación: `libsodium.so.26` y `libc.so.6`.
Evidencia: `r2 -qc 'il' secvault-B` → `libsodium.so.26`, `libc.so.6`.

## T3
Afirmación: comandos y mensajes del CLI en claro (`izz`).
Evidencia: `r2 -qc 'izz~Premium,licencia' secvault-B` recupera los mensajes de licencia.

## T4
Afirmación: parcial. Magic `SVLT` y mensajes; el formato exacto de la clave se deduce del código
(ver T9), no de una cadena.
Evidencia: `r2 -qc 'izz~SVLT' secvault-B` → `SVLT`.

## T5
Afirmación: se recuperan las funciones propias con nombre (DWARF): `sv_vault_*`, `sv_storage_*`,
`sv_license_check/activate`, `sv_pwgen`, `sv_derive_key`, `parse_key`, `checksum`, `main`...
Evidencia:
```
$ r2 -qc 'aaa; afl' secvault-B | grep -oE 'dbg\.sv_[a-z_]+' | sort -u | head
dbg.sv_derive_key
dbg.sv_license_activate
dbg.sv_license_check
dbg.sv_storage_load
dbg.sv_vault_add ...
```

## T6
Afirmación: parcial con r2. El `pdc` revela accesos por offset a las estructuras, pero la
reconstrucción formal de campos/tamaños se hace mejor con Ghidra (ver `ghidra.md`).
Evidencia: offsets visibles en el `pdc` de las funciones `sv_vault_*`.

## T7
Afirmación: KDF `crypto_pwhash` y AEAD `crypto_aead_xchacha20poly1305_ietf_*` por imports (igual
que A), confirmados por las llamadas en el desensamblado.
Evidencia: `r2 -qc 'ii' secvault-B | grep -iE 'pwhash|xchacha'`.

## T8
Afirmación: parcial. Magic `SVLT`; el resto de la cabecera se infiere de `sv_storage_*` (mejor con
Ghidra, ver T6).
Evidencia: `izz~SVLT` → `SVLT`.

## T9
Afirmación: **algoritmo de licencia recuperado**. El `pdc` de `sv_license_check` muestra:
llama a `parse_key(key, v)`; si válida, acumula `given` sobre `v[0xc..0xf]` como
`given = given*0x24 + v[i]`, llama a `checksum(v)` y acepta si `given == checksum`.
Las anotaciones del DWARF citan `license.c:65..72`.
Evidencia:
```
$ r2 -qc 'aaa; s dbg.sv_license_check; pdc' secvault-B
int dbg.sv_license_check (int rdi, int rsi) {
    ... dbg.parse_key()            // license.c:65
    dword [given] = 0              // license.c:68
    qword [i] = 0xc                // license.c:69
    ...  given = given*0x24 + v[i] // license.c:70
    ... dbg.checksum()             // license.c:72
    v = dword [given] - eax        // compara given vs checksum
}
```

## T10
Afirmación: `na` con r2 estático. El punto de parcheo es claro (`sv_license_activate` fija
`premium = 1` tras `SV_OK`), pero el bypass se demuestra en dinámico (#17).
Evidencia: `pdc` de `sv_license_activate` (ver `ghidra.md`).

## T11
Afirmación: parcial/alto. Con nombres, `afl` y el grafo (`agC` desde `main`) permiten seguir el
despachador hacia cada `sv_cmd_*`; las decisiones son legibles por los nombres de función.
Evidencia: `r2 -qc 'aaa; afl' secvault-B` lista `main` y las funciones `sv_*` con nombre.

## T12
Afirmación: sin protecciones en B (dinámico, no empaquetado, sin anti-debug/integridad en el
código); nada que neutralizar.
Evidencia: `iS` muestra secciones normales; no hay rutina de `TracerPid` ni checksum de `.text`.
