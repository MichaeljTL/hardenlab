---
label: E
tool: binwalk
tool_version: 2.4.3
config: default (y -E para entropía)
analyst: MichaeljTL
release: bin-v2
binary_sha256: fdd9156ac83853c6f453d6fda23be126fd2f1e70ba968b9e1b6e5b8ffe945a00
order: 5
time_min: 5
scores: {T1: 1, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: 1}
misread: [T12]   # verificación posterior (#20): firmas falsas de binwalk
scorer: MichaeljTL
---

## T1
Afirmación: ELF de 64 bits LSB, x86-64, version 1 (GNU/Linux).
Evidencia:
```
$ binwalk secvault-E
0  0x0  ELF, 64-bit LSB executable, AMD x86-64, version 1 (GNU/Linux)
```

## T2
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T3
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T4
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T5
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T6
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T7
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T8
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T9
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T10
Afirmación: no se recupera con esta herramienta (no ejecuta el binario).
Evidencia: —

## T11
Afirmación: no se recupera con esta herramienta.
Evidencia: —

## T12
Afirmación: **no empaquetado**. La entropía arranca baja (~0.31) y sube por tramos hasta ~0.97 (datos
de la libc estática), pero **no** es uniformemente alta ni hay firma de empaquetador. binwalk marca
algunas firmas (ESP32, PGP key) que son **falsos positivos** sobre datos estáticos de alta entropía,
no archivos embebidos reales.
Evidencia:
```
$ binwalk -E secvault-E
0        0x0      Falling entropy edge (0.307656)
766976   0xBB400  Falling entropy edge (0.783181)
848896   0xCF400  Rising entropy edge (0.975010)
# (binwalk reporta "ESP Image"/"PGP ... key": falsos positivos sobre libc estática)
```

## Verificación posterior (#20)
Corrección del juez, 2026-12-16 (hallazgo H1 de la auditoría). No cambia ningún puntaje: solo
agrega `T12` a `misread`. Se volvió a ejecutar `binwalk` 2.4.3 (escaneo de firmas por defecto)
sobre el binario descargado de la Release, con SHA-256 verificado (`fdd9156ac83853c6f453d6fda23be126fd2f1e70ba968b9e1b6e5b8ffe945a00`).
binwalk reporta firmas de archivos embebidos que **no existen** en SecVault: SecVault no contiene
claves PGP ni imágenes de firmware ESP32/JBOOT; los bytes pertenecen a la libc y a libsodium
enlazadas estáticamente. Es un resultado incorrecto de la herramienta sobre el objetivo T12
(empaquetado/componentes embebidos). Las firmas `AES S-Box` se verificaron en la auditoría de cierre (2026-12-16) contra el binario de la
Release: los bytes en esos offsets coinciden exactamente con las tablas S-box directa (`63 7c 77 7b...`)
e inversa (`52 09 6a d5...`) de Rijndael. Son tablas AES reales del código criptográfico enlazado
estáticamente, de modo que en esas firmas binwalk acierta y no se cuentan como error.
Evidencia (salida recortada):
```
$ binwalk secvault-E
0             0x0             ELF, 64-bit LSB executable, AMD x86-64, version 1 (GNU/Linux)
233189        0x38EE5         ESP Image (ESP32): segment count: 10, flash mode: QUIO, flash size: 16MB, entry address: 0x902484c7, hash: none
459082        0x7014A         PGP RSA encrypted session key - keyid: 488B 780883E7 RSA (Encrypt or Sign) 1024b
734400        0xB34C0         AES Inverse S-Box
734688        0xB35E0         AES S-Box
820264        0xC8428         ESP Image (ESP32): segment count: 3, flash mode: QUIO, flash speed: 40MHz, flash size: 1MB, entry address: 0x0, hash: none
821728        0xC89E0         ESP Image (ESP32): segment count: 4, flash mode: QUIO, flash speed: 40MHz, flash size: 1MB, entry address: 0x0, hash: none
```
