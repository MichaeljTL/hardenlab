---
label: D
tool: strings
tool_version: 2.47.50.20261120
config: -a
analyst: MichaeljTL
release: bin-v1
binary_sha256: e52eaf0e3823c73db42738056ff0bc4f43627835ac8db9b7a27d2db4b7045d32
order: 4
time_min: 15
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: no se recuperó nada relevante con esta herramienta.
Evidencia: —

## T2
Afirmación: no se recuperó el nombre de libsodium (estático).
Evidencia: `strings -a secvault-D | grep -c 'libsodium.so'` → `0`.

## T3
Afirmación: **hallazgo clave**: los comandos y mensajes **no aparecen en claro**; este binario cifra
las cadenas. Ni los comandos sueltos ni el mensaje acentuado se recuperan con `strings`.
Evidencia:
```
$ for s in init add get list activate; do printf '[%s]=%s ' "$s" "$(strings -a secvault-D | grep -cE "^$s$")"; done
[init]=0 [add]=0 [get]=0 [list]=0 [activate]=0
$ grep -ac "$(printf 'Las contrase\303\261as no coinciden')" secvault-D
0
$ strings -a secvault-D | grep -E 'Uso: secvault|Licencia Premium|El sitio no existe'
(sin salida)
```

## T4
Afirmación: parcial. El magic `SVLT` **sí** aparece (no es cadena de usuario, no se cifra). El resto
de datos sensibles no se recupera.
Evidencia:
```
$ strings -a secvault-D | grep SVLT
SVLT
```

## T5
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T6
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T7
Afirmación: no se recuperó nada con esta herramienta (nombres de cripto ausentes).
Evidencia: `strings -a secvault-D | grep -cE 'pwhash|xchacha'` → `0`.

## T8
Afirmación: parcial. Solo el magic `SVLT`.
Evidencia: `strings -a secvault-D | grep SVLT` → `SVLT`.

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
Afirmación: la ausencia de cadenas de usuario en claro (frente a C) es indicio de ofuscación de
cadenas, pero `strings` por sí solo no caracteriza la técnica.
Evidencia: comparación con C (mismas cadenas visibles allí, ausentes aquí).
