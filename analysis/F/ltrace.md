---
label: F
tool: ltrace
tool_version: 0.7.91
config: default
analyst: MichaeljTL
release: bin-v2
binary_sha256: 564bc9e4e37872617ef367fb8bebb0088288140b9a8e2654dad1f8f1027257f6
order: 6
time_min: 10
scores: {T1: na, T2: 1, T3: na, T4: na, T5: na, T6: na, T7: 0, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: MichaeljTL
---

## T1
Afirmación: parcial — ltrace confirma enlazado **estático** (y empaquetado) por no poder instrumentar.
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
Afirmación: **no se recupera**: ltrace falla sobre estático (sin `.dynsym`); el empaquetado UPX lo
impide aún más. Para cripto habría que `upx -d` + gdb/Ghidra.
Evidencia:
```
$ ltrace ./secvault-F --password-stdin list /tmp/vf.svlt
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
Afirmación: na como instrumentación; ltrace (vía `ptrace`) también dispararía el anti-debug del
payload desempacado.
Evidencia: `strace.md` de F (TAMPER bajo trazador).
