---
label: X                 # etiqueta del binario (A–F)
tool: file               # file | readelf | objdump | strings | binwalk | ghidra | radare2 | gdb | strace | ltrace
tool_version: 0.0.0      # salida de `<herramienta> --version`
config: default          # opciones distintas de las de por defecto, o "default"
analyst: <usuario-github>
release: bin-v1          # bin-v1 o bin-v2
binary_sha256: <debe coincidir con SHA256SUMS de la Release>
order: 1                 # posición de este binario en el orden de análisis del analista
time_min: 0
# Lo completa el juez en M4 (#19), NO el analista:
scores: {T1: na, T2: na, T3: na, T4: na, T5: na, T6: na, T7: na, T8: na, T9: na, T10: na, T11: na, T12: na}
misread: []
scorer: <usuario-github>
---

<!--
Instrucciones (borrar al llenar):
- Una sección ## T<k> por cada objetivo T1–T12, aunque sea "no se recuperó nada".
- Afirmación: lo que ESTA herramienta permite concluir (caja gris: solo su salida cuenta).
- Evidencia: comando exacto copiable + salida recortada y/o captura
  en img/<herramienta>-T<k>-<desc>.png. Cada afirmación positiva lleva su captura.
- Ver analysis/PROTOCOLO.md y el contrato C6 en docs/CONTRATOS.md.
-->

## T1
Afirmación: …
Evidencia:
```
<comando exacto y salida recortada>
```

## T2
Afirmación: …
Evidencia:

## T3
Afirmación: …
Evidencia:

## T4
Afirmación: …
Evidencia:

## T5
Afirmación: …
Evidencia:

## T6
Afirmación: …
Evidencia:

## T7
Afirmación: …
Evidencia:

## T8
Afirmación: …
Evidencia:

## T9
Afirmación: …
Evidencia:

## T10
Afirmación: …
Evidencia:

## T11
Afirmación: …
Evidencia:

## T12
Afirmación: …
Evidencia:
