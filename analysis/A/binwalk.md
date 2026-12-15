---
label: A
tool: binwalk
tool_version: 2.4.3
config: default (y -E para entropía)
analyst: MichaeljTL
release: bin-v1
binary_sha256: 989209af21e1d58be5c84a94135d89e21e59be1d4fdfbcd331f53b9645f0b082
order: 1
time_min: 5
scores: {T1: 1, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: 1}
misread: []
scorer: MichaeljTL
---

## T1
Afirmación: identifica el contenedor como ELF de 64 bits LSB, x86-64, version 1 (SYSV).
Evidencia:
```
$ binwalk secvault-A
DECIMAL   HEXADECIMAL   DESCRIPTION
0         0x0           ELF, 64-bit LSB shared object, AMD x86-64, version 1 (SYSV)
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
Afirmación: no se recuperó nada con esta herramienta (por su naturaleza, binwalk no ejecuta el binario).
Evidencia: —

## T11
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T12
Afirmación: la entropía es baja y sin mesetas altas (`binwalk -E` reporta un borde de entropía
descendente ~0.30), consistente con un binario **no empaquetado** (sin UPX ni secciones comprimidas).
Evidencia:
```
$ binwalk -E secvault-A
0   0x0   Falling entropy edge (0.295812)
```
