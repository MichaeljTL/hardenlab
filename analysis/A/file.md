---
label: A
tool: file
tool_version: file-5.47
config: default
analyst: MichaeljTL
release: bin-v1
binary_sha256: 989209af21e1d58be5c84a94135d89e21e59be1d4fdfbcd331f53b9645f0b082
order: 1
time_min: 5
scores: {T1: 1, T2: 1, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: 1}
misread: []
scorer: MichaeljTL
---

## T1
Afirmación: ELF de 64 bits, little-endian, ejecutable PIE para x86-64, enlazado dinámicamente
(intérprete `/lib64/ld-linux-x86-64.so.2`), con BuildID y **stripped**. `file` no reporta NX, RELRO
ni canary.
Evidencia:
```
$ file secvault-A
secvault-A: ELF 64-bit LSB pie executable, x86-64, version 1 (SYSV), dynamically linked,
interpreter /lib64/ld-linux-x86-64.so.2, BuildID[sha1]=89118284ee7aca188ce8e7c0c2941370550b7435,
for GNU/Linux 3.2.0, stripped
```

## T2
Afirmación: indica "dynamically linked", pero no nombra ninguna biblioteca concreta.
Evidencia: misma salida de T1 ("dynamically linked").

## T3
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: `file` no inspecciona el contenido de `.rodata`.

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
Afirmación: no se recuperó nada con esta herramienta (por su naturaleza, `file` no ejecuta el binario).
Evidencia: —

## T11
Afirmación: no se recuperó nada con esta herramienta.
Evidencia: —

## T12
Afirmación: `file` no reporta empaquetado; describe un ELF estándar, no un contenedor comprimido.
Evidencia: misma salida de T1 (sin mención de UPX ni de datos comprimidos).
