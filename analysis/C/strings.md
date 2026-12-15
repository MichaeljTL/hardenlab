---
label: C
tool: strings
tool_version: 2.47.50.20261120
config: -a
analyst: MichaeljTL
release: bin-v1
binary_sha256: cbe9fa39d3e6bfb74d7c32be6b231d00b3b94d7721d16a3749be98f2a60c74e3
order: 3
time_min: 15
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: no se recuperó nada relevante con esta herramienta.
Evidencia: —

## T2
Afirmación: no se recuperó el nombre de libsodium como biblioteca (estático: no hay `libsodium.so`).
Evidencia:
```
$ strings -a secvault-C | grep -c 'libsodium.so'
0
```

## T3
Afirmación: a pesar de ser estático y stripped, los comandos y mensajes siguen **en claro**
(este binario no cifra las cadenas). Incluye el mensaje acentuado "Las contraseñas no coinciden".
Evidencia:
```
$ strings -a secvault-C | grep -E 'Uso: secvault|Licencia Premium|El sitio no existe'
Uso: secvault [--password-stdin] <comando> [argumentos]
Licencia Premium activada
El sitio no existe
$ grep -ac "$(printf 'Las contrase\303\261as no coinciden')" secvault-C
1
```

## T4
Afirmación: parcial. Magic `SVLT`; no se observa el formato de la clave de licencia.
Evidencia:
```
$ strings -a secvault-C | grep SVLT
SVLT
```

## T5
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T6
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T7
Afirmación: no se recuperó nada con esta herramienta: los nombres de las primitivas de libsodium
(`crypto_pwhash`, `xchacha20poly1305`) **no aparecen** como cadenas (estático + stripped).
Evidencia:
```
$ strings -a secvault-C | grep -cE 'pwhash|xchacha'
0
```

## T8
Afirmación: parcial. Magic `SVLT` visible; sin el layout de la cabecera.
Evidencia: `strings -a secvault-C | grep SVLT` → `SVLT`.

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
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —
