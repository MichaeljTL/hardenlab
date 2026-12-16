# 7. Dificultades encontradas

Siguiendo la consigna, se reportan también los **procedimientos que no dieron el resultado
esperado**, porque son parte del aprendizaje del análisis real.

- **Ghidra sin PyGhidra (Jython):** el primer intento de automatizar la descompilación con
  un *postScript* en Python falló (*"Ghidra was not started with PyGhidra. Python is not
  available"*). Se reescribió el script en **Java**, que sí funcionó con `analyzeHeadless`.

- **Anclaje por cadenas en Ghidra:** sobre los binarios *stripped* (A, C) el
  `getReferencesTo` automático de las cadenas de licencia devolvió **0 funciones**: las
  cadenas se alcanzan vía una tabla de punteros, de modo que aislar la rutina exige
  navegación manual en la GUI, no capturable como texto en el flujo headless. Se documentó
  como limitación en lugar de inflar el resultado.

- **`radare2 aaa` en binarios estáticos:** el análisis completo sobre los estáticos (toda la
  libc, ~1 MB) **excede los 240 s** y se abortó. Se sustituyó por comandos que no requieren
  análisis completo (`iI`, `iS`, `ii`, `izz`), a costa de no poder nombrar funciones.

- **`ltrace` sobre binarios estáticos:** falla con *"Couldn't find .dynsym or .dynstr"*: sin
  tabla de símbolos dinámicos no hay frontera de biblioteca que interceptar. En L4/L5′,
  además, `ltrace` (basado en `ptrace`) dispararía el propio anti-debug.

- **Anti-debug que corta el análisis dinámico (E, F):** bajo `gdb`/`strace`/`ltrace` los
  binarios L4/L5′ terminan con **código 10 (TAMPER)** antes de operar, por lo que `strace`
  no llega a observar la E/S del vault. Hubo que **neutralizar** el anti-debug (redirigir
  `/proc/self/status` a un archivo con `TracerPid: 0`) para continuar, y en F además
  **desempacar** con `upx -d` primero.

- **Parche binario del bypass (T10):** un primer intento de parcheo en el offset de
  `sv_license_check` produjo un *segfault* transitorio (exit 139); al repetir el
  procedimiento con el mismo offset (`0x2a41`) funcionó y el binario parcheado activó
  Premium (exit 0). **Causa no determinada.** En la auditoría de cierre (#20) se buscó el
  registro de los comandos del primer intento: el historial de shell disponible no contiene el
  parche, y el entorno donde se hizo no se conservó, así que la causa no puede sustentarse. Una
  hipótesis, no verificada, es que el primer intento no aplicó los bytes en el lugar correcto
  (por ejemplo, un `dd` sin `conv=notrunc` trunca el archivo). El resultado de T10 **no depende
  de este parche**: el puntaje 2 se apoya en el script `analysis/B/bypass.gdb`, reproducible.

- **Falsos positivos de `binwalk`:** sobre los datos de alta entropía de la libc estática,
  `binwalk` marcó firmas inexistentes ("ESP Image", "PGP key"). Se verificó que eran falsos
  positivos y no archivos embebidos reales.

- **Un solo juez:** el mismo integrante analizó y puntuó. El re-puntaje de control de 10
  fichas dio un κ de Cohen **intra-evaluador de 0,95** (116/120 celdas iguales). Mide la
  estabilidad del rubro, no el acuerdo entre personas. Se preparó un kit a ciegas para un
  evaluador independiente, que no llegó a aplicarse (`analysis/segundo-juez.md`).

En conjunto, estas dificultades ilustran que el *hardening* no siempre "impide" el análisis,
pero **encarece cada paso** y obliga a cambiar de herramienta o de enfoque.
