---
label: B
tool: ghidra
tool_version: 12.2
config: analyzeHeadless + postScript Java (DecompInterface, DataTypeManager)
analyst: MichaeljTL
release: bin-v1
binary_sha256: a668fe5a6f610a001fb92d31473a845da64bbdb89bb302be281bd6a961aaa2ef
order: 2
time_min: 40
scores: {T1: 2, T2: 2, T3: 2, T4: 1, T5: 2, T6: 2, T7: 2, T8: 1, T9: 2, T10: 1, T11: 1, T12: 1}
misread: []
scorer: MichaeljTL
---

## T1
Afirmación: Ghidra importa y analiza B en ~18 s; reconoce ELF64 x86-64 y, por el DWARF, nombra
funciones, variables y tipos (no stripped).
Evidencia: `REPORT: Analysis succeeded ... Total Time 18 secs`; el decompilador emite nombres
propios (`sv_license_check`, `parse_key`, ...).

## T2
Afirmación: Ghidra resuelve las llamadas a `libsodium` y `libc` en el árbol de símbolos importados.
Evidencia: PLT con `crypto_pwhash`, `crypto_aead_xchacha20poly1305_ietf_*` (ver T7).

## T3
Afirmación: las cadenas del CLI aparecen en claro en la vista de datos y en el pseudocódigo.
Evidencia: literales recuperados en el decompilador (mensajes de licencia).

## T4
Afirmación: parcial. Magic `SVLT`; el formato de la clave se obtiene del código (T9), no de una
cadena.
Evidencia: `SVLT` en `.text`/datos.

## T5
Afirmación: se recuperan las funciones propias con nombre y firma. Ejemplo:
`sv_status sv_license_activate(sv_vault *v, char *key)`.
Evidencia: ver decompilación en T9/T10.

## T6
Afirmación: **estructuras reconstruidas** (campos y tamaños) desde el DataTypeManager:
```c
struct sv_entry {   // size 264
    char   site[64];      // +0
    char   user[64];      // +64
    char   pass[128];     // +128
    int64_t created_at;   // +256
};
struct sv_vault {   // size 33800
    uint32_t count;              // +0
    uint8_t  premium;            // +4
    struct sv_entry entries[128];// +8
};
struct sv_cli { int from_stdin; int argc; char **argv; };     // size 16
struct sv_session { char *master; struct sv_vault *vault; };  // size 16
```
Evidencia:
```
######## STRUCTS
=== struct sv_entry (size 264) ===  +0 char[64] site / +64 char[64] user / +128 char[128] pass / +256 int64_t created_at
=== struct sv_vault (size 33800) === +0 uint32_t count / +4 uint8_t premium / +8 sv_entry[128] entries
=== struct sv_cli (size 16) === / === struct sv_session (size 16) ===
```

## T7
Afirmación: KDF **Argon2** (`crypto_pwhash`) y AEAD **XChaCha20-Poly1305**
(`crypto_aead_xchacha20poly1305_ietf_encrypt/decrypt`), por los símbolos importados y las llamadas.
Evidencia: PLT/imports resueltos por Ghidra (coincide con `readelf --dyn-syms`, #15).

## T8
Afirmación: parcial/alto. Las funciones `sv_storage_*` y la estructura `sv_entry`/`sv_vault`
(T6) dan el contenido serializado; el magic es `SVLT`. El layout exacto en disco se confirmaría
decompilando `sv_storage_save`.
Evidencia: estructuras de T6 + magic `SVLT`.

## T9
Afirmación: **algoritmo de licencia completamente recuperado** (decompilación limpia):
- `parse_key`: la clave debe medir 19 chars (`strnlen==0x13`), formato `XXXX-XXXX-XXXX-XXXX`
  (guion cuando `(i+1)%5==0`); cada carácter no-guion pasa por `char_value()` → arreglo `v[16]`.
- `checksum(v)`: `h=0x5ec7a17d; for i in 0..11: h = (h>>5) ^ (h*0x1f + v[i]*(i+7)); return h % 0x19a100`.
- `sv_license_check`: tras `parse_key`, `given = Σ v[12..15] con given=given*0x24+v[i]`; es válida
  si `given == checksum(v[0..11])`.
Con esto se puede escribir un **keygen** (puntaje 2 de T9).
Evidencia:
```c
sv_status sv_license_check(char *key) {
  uint v[16];
  if (parse_key(key,v)==0) return SV_ERR_LICENSE;
  given = 0;
  for (i=0xc; i<0x10; i++) given = v[i] + given*0x24;
  if (given == checksum(v)) return SV_OK;
  return SV_ERR_LICENSE;
}
uint32_t checksum(uint *p){ uint32_t h=0x5ec7a17d;
  for(i=0;i<0xc;i++) h = h>>5 ^ h*0x1f + p[i]*(i+7); return h%0x19a100; }
```

## Verificación posterior (#20)
Auditoría de cierre, 2026-12-16. Para comprobar que el algoritmo recuperado basta para un keygen (T9=2),
se escribió un generador que implementa **solo** lo recuperado en esta ficha: checksum con `h=0x5ec7a17d`,
multiplicador `0x1f` y `% 0x19a100`; `given` en base `0x24`; alfabeto base-36 `[0-9A-Z]` de `char_value`.
El binario B de la Release (SHA-256 `a668fe5a...`) **aceptó** la clave generada y rechazó una inventada.
No cambia el puntaje; documenta la ejecución del keygen contra el binario.
Evidencia:
```
clave del keygen (algoritmo recuperado): HARD-ENLA-B123-5V3J
$ echo PW | ./secvault-B --password-stdin activate v.svlt AAAA-BBBB-CCCC-DDDD
Clave de licencia inválida            (exit 9)
$ echo PW | ./secvault-B --password-stdin activate v.svlt HARD-ENLA-B123-5V3J
Licencia Premium activada             (exit 0)
```

## T10
Afirmación: parcial (static). Punto de parcheo identificado: `sv_license_activate` fija
`v->premium = 1` solo si `sv_license_check(key)==SV_OK`; parchear ese salto o `premium` daría
Premium sin clave. El bypass reproducible se demuestra en dinámico (#17).
Evidencia:
```c
sv_status sv_license_activate(sv_vault *v, char *key) {
  if (v==0) return SV_ERR_ARG;
  st = sv_license_check(key);
  if (st==SV_OK) v->premium = 1;
  return st;
}
```

## T11
Afirmación: parcial. Ghidra decompila cualquier función por nombre; `main` y las `sv_cmd_*` son
accesibles, de modo que el despachador de los 8 comandos es reconstruible (no decompilado aquí en
detalle por tiempo).
Evidencia: lista de funciones con nombre (T5); `main` presente.

## T12
Afirmación: sin protecciones en B; Ghidra no halla rutina de `TracerPid` ni verificación de
integridad de `.text`, y el binario no está empaquetado.
Evidencia: no aparecen `sv_being_traced`/`sv_integrity_ok` en el árbol de funciones de B.
