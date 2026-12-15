---
label: F
tool: strings
tool_version: 2.47.50.20261120
config: -a (y upx -d sobre una copia para la fase de neutralización)
analyst: MichaeljTL
release: bin-v2
binary_sha256: 564bc9e4e37872617ef367fb8bebb0088288140b9a8e2654dad1f8f1027257f6
order: 6
time_min: 20
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: no se recupera nada relevante del binario original (empaquetado).
Evidencia: —

## T2
Afirmación: no se recupera (empaquetado; libsodium no visible hasta desempacar).
Evidencia: —

## T3
Afirmación: las cadenas de usuario **no** aparecen en el empaquetado (están comprimidas). Tras
`upx -d` tampoco salen en claro (el binario interno además las cifra).
Evidencia:
```
$ strings -a secvault-F | grep -c 'Licencia Premium activada'    # => 0
# tras desempacar:
$ strings -a F_unpacked | grep -c 'Licencia Premium activada'    # => 0
$ grep -ac "$(printf 'Las contrase\303\261as no coinciden')" F_unpacked   # => 0
```

## T4
Afirmación: parcial. El magic `SVLT` aparece 1 vez incluso empaquetado; tras desempacar, 1 vez.
Evidencia:
```
$ strings -a secvault-F | grep -c '^SVLT$'      # => 1
```

## T5
Afirmación: no se recupera.
Evidencia: —

## T6
Afirmación: no se recupera.
Evidencia: —

## T7
Afirmación: no se recupera (cifrado/empaquetado).
Evidencia: —

## T8
Afirmación: parcial. Solo el magic `SVLT`.
Evidencia: salida de T4.

## T9
Afirmación: no se recupera.
Evidencia: —

## T10
Afirmación: no se recupera con esta herramienta (no ejecuta el binario).
Evidencia: —

## T11
Afirmación: no se recupera.
Evidencia: —

## T12
Afirmación: **empaquetado UPX detectado y neutralizado**. `strings` del original muestra el stub UPX:
magic `UPX!` (4 veces), el banner "This file is packed with the UPX executable packer" y el
copyright "UPX 4.24 ... the UPX Team". Neutralización: `upx -t` valida y `upx -d` desempaca
(439112 → 978599 bytes, 44.87 %). El binario interno resulta **estático, stripped**, compilado con
**clang 21.1.8** (`.comment`) y con **anti-debug** (`TracerPid`=1) y cadenas cifradas — es decir,
bajo el UPX hay las mismas protecciones que E.
Evidencia:
```
$ strings -a secvault-F | grep -iE 'UPX|packed with'
$Id: UPX 4.24 Copyright (C) 1996-2024 the UPX Team. All Rights Reserved. $
$Info: This file is packed with the UPX executable packer http://upx.sf.net $
UPX!
$ upx -d secvault-F -o F_unpacked      # 439112 <- 978599  44.87%  linux/amd64
$ readelf -p .comment F_unpacked | grep -i clang
  Debian clang version 21.1.8 (15)
$ strings -a F_unpacked | grep -c TracerPid     # => 1
```
