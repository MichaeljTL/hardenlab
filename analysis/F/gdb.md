---
label: F
tool: gdb
tool_version: 18.1 (Debian)
config: -batch; sobre el empaquetado y sobre el desempacado
analyst: MichaeljTL
release: bin-v2
binary_sha256: 564bc9e4e37872617ef367fb8bebb0088288140b9a8e2654dad1f8f1027257f6
order: 6
time_min: 35
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <juez>
---

## T1
Afirmación: empaquetado UPX. Bajo gdb, el stub descomprime en memoria y el payload corre; como E,
tiene **anti-debug** y termina con TAMPER bajo trazador.
Evidencia: `strace` F → `exit=10` (equivalente bajo gdb); ver `strace.md`/`strings.md`.

## T2
Afirmación: na.
Evidencia: —

## T3
Afirmación: cadenas de usuario cifradas (como E); en ejecución se descifran, pero anti-debug + UPX lo
complican hasta neutralizar.
Evidencia: —

## T4
Afirmación: na.
Evidencia: —

## T5
Afirmación: no se recuperan nombres (stripped); además el empaquetado oculta el código hasta
desempacar.
Evidencia: `info functions sv_` sin resultados.

## T6
Afirmación: no se recupera.
Evidencia: —

## T7
Afirmación: na.
Evidencia: —

## T8
Afirmación: na — ver strace.
Evidencia: —

## T9
Afirmación: observable solo tras desempacar (`upx -d`) y neutralizar el anti-debug; luego igual que E.
Evidencia: `analysis/F/strings.md` (upx -d) + `analysis/E/gdb.md` T12.

## T10
Afirmación: el bypass exige desempacar + neutralizar anti-debug + técnica de B; demostración
reproducible hecha sobre B.
Evidencia: `analysis/B/gdb.md` T10.

## T11
Afirmación: no observable hasta desempacar/neutralizar.
Evidencia: T1.

## T12
Afirmación: **protecciones apiladas** (UPX + anti-debug). UPX se neutraliza con `upx -d`
(ver `strings.md`); el binario interno trae el **mismo anti-debug** que E (bajo strace/gdb sale con
TAMPER), neutralizable por la misma redirección de `/proc/self/status` (ver `analysis/E/gdb.md` T12).
Evidencia:
```
$ printf 'master123\n' | strace -f -o /dev/null ./secvault-F --password-stdin list /tmp/vf.svlt; echo $?
10
```
