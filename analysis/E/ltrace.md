---
label: E
tool: ltrace
tool_version: 0.7.91
config: default
analyst: MichaeljTL
release: bin-v2
binary_sha256: fdd9156ac83853c6f453d6fda23be126fd2f1e70ba968b9e1b6e5b8ffe945a00
order: 5
time_min: 10
scores: {T1: na, T2: 1, T3: na, T4: na, T5: na, T6: na, T7: 0, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: MichaeljTL
---

## T1
Afirmación: parcial — ltrace confirma enlazado **estático** por no poder instrumentar.
Evidencia: ver T7.

## T2
Afirmación: estático.
Evidencia: ver T7.

## T3
Afirmación: na.
Evidencia: —

## T4
Afirmación: na.
Evidencia: —

## T5
Afirmación: na.
Evidencia: —

## T6
Afirmación: na.
Evidencia: —

## T7
Afirmación: **no se recupera**: ltrace falla sobre estático (sin `.dynsym`). Además, ltrace usa
`ptrace`, por lo que incluso si funcionara dispararía el anti-debug (ver `strace.md` T12).
Evidencia:
```
$ ltrace ./secvault-E --password-stdin list /tmp/ve.svlt
Couldn't find .dynsym or .dynstr in "/proc/.../exe"
```

## T8
Afirmación: na.
Evidencia: —

## T9
Afirmación: na.
Evidencia: —

## T10
Afirmación: na.
Evidencia: —

## T11
Afirmación: na.
Evidencia: —

## T12
Afirmación: na como instrumentación; nota: ltrace (basado en `ptrace`) también activaría el
anti-debug de E, como strace/gdb.
Evidencia: `strace.md`/`gdb.md` de E (TAMPER bajo trazador).
