---
label: D
tool: binwalk
tool_version: 2.4.3
config: default (y -E para entropía)
analyst: MichaeljTL
release: bin-v1
binary_sha256: e52eaf0e3823c73db42738056ff0bc4f43627835ac8db9b7a27d2db4b7045d32
order: 4
time_min: 5
scores: {T1: 1, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: 1}
misread: [T12]   # verificación posterior (#20): firmas falsas de binwalk
scorer: MichaeljTL
---

## T1
Afirmación: ELF de 64 bits LSB, x86-64, version 1 (SYSV).
Evidencia:
```
$ binwalk secvault-D
0  0x0  ELF, 64-bit LSB ... AMD x86-64, version 1 (SYSV)
```

## T2
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T3
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T4
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T5
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T6
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T7
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T8
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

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
Afirmación: entropía similar a C (arranca ~0.31, sube hacia el final por los datos de la libc
estática); sin firma de empaquetador. No se observa empaquetado.
Evidencia:
```
$ binwalk -E secvault-D
0        0x0      Falling entropy edge (0.308142)
735232   0xB3800  Falling entropy edge (0.618802)
766976   0xBB400  Falling entropy edge (0.781265)
```

## Verificación posterior (#20)
Corrección del juez, 2026-12-16 (hallazgo H1 de la auditoría). No cambia ningún puntaje: solo
agrega `T12` a `misread`. Se volvió a ejecutar `binwalk` 2.4.3 (escaneo de firmas por defecto)
sobre el binario descargado de la Release, con SHA-256 verificado (`e52eaf0e3823c73db42738056ff0bc4f43627835ac8db9b7a27d2db4b7045d32`).
binwalk reporta firmas de archivos embebidos que **no existen** en SecVault: SecVault no contiene
claves PGP ni imágenes de firmware ESP32/JBOOT; los bytes pertenecen a la libc y a libsodium
enlazadas estáticamente. Es un resultado incorrecto de la herramienta sobre el objetivo T12
(empaquetado/componentes embebidos). Las firmas `AES S-Box` se verificaron en la auditoría de cierre (2026-12-16) contra el binario de la
Release: los bytes en esos offsets coinciden exactamente con las tablas S-box directa (`63 7c 77 7b...`)
e inversa (`52 09 6a d5...`) de Rijndael. Son tablas AES reales del código criptográfico enlazado
estáticamente, de modo que en esas firmas binwalk acierta y no se cuentan como error.
Evidencia (salida recortada):
```
$ binwalk secvault-D
0             0x0             ELF, 64-bit LSB executable, AMD x86-64, version 1 (GNU/Linux)
455882        0x6F4CA         PGP RSA encrypted session key - keyid: 488B 780883E7 RSA (Encrypt or Sign) 1024b
734368        0xB34A0         AES Inverse S-Box
734656        0xB35C0         AES S-Box
819848        0xC8288         ESP Image (ESP32): segment count: 3, flash mode: QUIO, flash speed: 40MHz, flash size: 1MB, entry address: 0x0, hash: none
821312        0xC8840         ESP Image (ESP32): segment count: 4, flash mode: QUIO, flash speed: 40MHz, flash size: 1MB, entry address: 0x0, hash: none
```
