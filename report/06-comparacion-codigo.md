# 6. Comparación con el código fuente

Tras el análisis a ciegas, se contrastó cada ficha con el código fuente real
(`docs/ground-truth.md`). El juez puntuó los doce objetivos de las 60 fichas (seis binarios
× diez herramientas) y `tools/build_matrix.py` generó la matriz de recuperación (C7).

## 6.1. Matriz de recuperación (porcentaje por herramienta y nivel)

Porcentaje sobre el máximo posible (2 por objetivo), sin contar los `na`:

| herramienta | L0 (B) | L1 (A) | L2 (C) | L3 (D) | L4 (E) | L5′ (F) |
|---|---|---|---|---|---|---|
| file | 50% | 50% | 50% | 50% | 50% | 50% |
| readelf | 75% | 44% | 25% | 25% | 25% | 17% |
| objdump | 44% | 33% | 19% | 19% | 19% | 14% |
| strings | 57% | 58% | 33% | 25% | 25% | 33% |
| binwalk | 50% | 50% | 50% | 50% | 50% | 50% |
| ghidra | 79% | 38% | 21% | 12% | 12% | 12% |
| radare2 | 75% | 42% | 25% | 17% | 17% | 17% |
| gdb | 42% | 21% | 21% | 21% | 17% | 12% |
| strace | 50% | 50% | 50% | 50% | 25% | 25% |
| ltrace | 67% | 67% | 25% | 25% | 25% | 25% |

## 6.2. Recuperado / perdido / mal interpretado por nivel

Celdas evaluadas (excluye `na`). Recuperado = puntaje 1 o 2; perdido = 0;
mal interpretado = objetivo marcado como `misread`:

| nivel | etiqueta | evaluado | recuperado | perdido | mal interpretado |
|---|---|---|---|---|---|
| L0 | B | 73 | 66 | 7 | 0 |
| L1 | A | 72 | 45 | 27 | 0 |
| L2 | C | 71 | 35 | 36 | 1 |
| L3 | D | 71 | 33 | 38 | 1 |
| L4 | E | 71 | 28 | 43 | 1 |
| L5′ | F | 67 | 25 | 42 | 0 |

Las tres celdas *mal interpretadas* son los falsos positivos de `binwalk` (T12) en C, D y E. Se
añadieron en una verificación posterior (#20): se volvió a ejecutar `binwalk` 2.4.3 sobre los
binarios de las Releases, con SHA-256 verificado, y la salida quedó en la sección *Verificación
posterior* de cada ficha. No cambia ningún porcentaje. En F no se marcó: el "ELF
processor-specific" en `0x110` dentro del stub de UPX no pudo verificarse como falso o verdadero.

## 6.3. Qué se pudo recuperar y qué no

**Recuperado en (casi) todos los niveles:** formato y arquitectura del ELF (`file`,
`readelf`); el magic `SVLT` del formato de archivo; la detección de empaquetado en L5′; las
rutas y la E/S del archivo de bóveda (`strace`).

**Recuperado sólo en los niveles bajos:**

- *Nombres de funciones y estructuras* (T5, T6): sólo en **L0**, gracias al DWARF; el
  `strip` (L1) los borra por completo. Es el salto más caro para el atacante (Ghidra pasa de
  79% a 38%).
- *Primitivas criptográficas* (T7): recuperables mientras hay enlazado **dinámico** (L0–L1,
  por los símbolos importados); el enlazado **estático** (L2) las oculta a las herramientas
  estáticas.
- *Comandos y mensajes* (T3): en claro hasta L2; el **cifrado de cadenas** de L3 los oculta
  a `strings`/decompiladores.

**Recuperado pese al hardening, por la vía dinámica:**

- *Algoritmo de licencia* (T9) y *bypass* (T10): la descompilación lo obtiene en L0; el
  **keygen** se verificó contra el binario real (claves generadas aceptadas). El bypass con
  `gdb` es reproducible en todos los niveles una vez ubicada la rutina.
- *Cadenas cifradas* (L3): se recuperan **dejando correr** el binario (las descifra en
  memoria), algo que `strings` estático no logra.

**No reconstruible sin esfuerzo manual fuerte:** en L3–L5′, aislar la rutina de licencia en
un binario estático *stripped* y con cadenas cifradas exige análisis de flujo manual desde
`entry`; el anti-debug (L4) y el UPX (L5′) añaden pasos (neutralizar TracerPid, `upx -d`)
antes de poder siquiera observar el programa.

## 6.4. Debilidades intencionales y caja gris

Se reitera (C2, C8) que el análisis es **de caja gris** y que las debilidades son
**intencionales**: la **licencia sin servidor** hace que el keygen sea inevitable una vez
descompilada la validación, y las protecciones L4/L5′ son **neutralizables** por diseño
(TracerPid por lectura de `/proc/self/status`, integridad por suma simple, UPX estándar).
El valor del laboratorio no es la invulnerabilidad, sino **medir cuánto encarece cada capa
el trabajo del atacante**.

## 6.5. `strings`: por qué L5′ (33 %) supera a L4 (25 %)

La diferencia está **en un solo objetivo, T12** (detección y neutralización de protecciones). En
el resto, las fichas `E/strings` y `F/strings` tienen puntajes idénticos (T2 0, T3 0, T4 1, T7 0,
T8 1): 3 de 12 puntos en E frente a 4 de 12 en F.

- En **E (L4)**, `strings` muestra `/proc/self/status`, `TracerPid:` y `HRDN-INTEGRITY`, lo que
  sugiere anti-debug e integridad, pero no cómo neutralizarlos: puntaje 1.
- En **F (L5′)**, UPX **se delata a sí mismo**: banner, copyright y magic `UPX!`. Detectar el
  empaquetado es trivial: puntaje 2.

Es la paradoja del empaquetador estándar: agrega una capa y, a la vez, una firma visible.

**Discusión metodológica pendiente.** El 2 de F también se apoya en `upx -d` y `readelf`,
registrados en la misma ficha. La regla de caja gris (`analysis/PROTOCOLO.md`) cuenta solo la
salida de la herramienta evaluada. Con un criterio estricto, T12 de `F/strings` sería 1 y
`strings` en L5′ bajaría a 25 %, igual que en L4. El puntaje **no se modificó**: queda declarado
como un caso límite del rubro que no altera la tendencia general de la matriz.

## 6.6. Debilidades de implementación observadas en el contraste

El contraste con el código dejó cinco debilidades de **implementación** que no son parte del
diseño intencional (6.4). No se corrigieron: `src/` debe seguir siendo el código exacto de los
binarios analizados (es idéntico al tag `src-v2`). Las líneas citadas son de ese tag.

**M1. Ctrl-C deja la terminal sin eco.**
- *Descripción:* `read_tty` apaga el eco antes del prompt y lo restaura al terminar la lectura.
  Si llega SIGINT en medio, el proceso muere y el eco no se restaura.
- *Evidencia:* `src/auth.c:81-82` documenta el límite y delega el manejo a `main.c`, pero
  `src/main.c` no instala ningún manejador (no hay `signal` ni `sigaction`).
- *Impacto:* bajo. La terminal queda sin eco hasta un `reset`; no expone secretos.
- *Solución futura:* un manejador con `sigaction` que restaure el `termios` guardado y luego
  termine.

**M2. El anti-debug revisa `TracerPid` una sola vez.**
- *Descripción:* `sv_harden_init` lee `/proc/self/status` solo al arrancar.
- *Evidencia:* `src/harden.c:28-50`. La neutralización está registrada en las fichas `E/gdb` y
  `F/gdb` (T12).
- *Impacto:* medio. Un depurador que se adjunta después (`gdb -p`) no se detecta, y basta
  falsear una única lectura del archivo para evadirlo.
- *Solución futura:* comprobaciones repetidas en puntos sensibles, `ptrace(PTRACE_TRACEME)` como
  segunda señal y respuestas diferidas en lugar de una salida inmediata con código fijo.

**M3. El checksum de integridad es una suma de bytes.**
- *Descripción:* `sv_integrity_ok` suma los bytes de `.text` y compara con `text_sum`.
- *Evidencia:* `src/harden.c:56-62`; el esquema está en `docs/ground-truth.md`.
- *Impacto:* medio. La suma no es criptográfica: un parche que conserve la suma, o que también
  reescriba el bloque `sv_integrity` (en `.data`, localizable por su magic visible
  `HRDN-INTEGRITY`), pasa la verificación. Es un razonamiento sobre el código; no se construyó
  ese parche.
- *Solución futura:* un hash criptográfico (BLAKE2b de libsodium) con el valor esperado
  protegido, o una firma verificada fuera del binario. Sin una raíz de confianza externa, sigue
  siendo una barrera de costo.

**M4. Las cadenas descifradas quedan en claro en el heap.**
- *Descripción:* en L3+, `SV_STR` descifra cada cadena una vez y la guarda en un búfer de
  `malloc` hasta el fin del proceso.
- *Evidencia:* `src/sv_strings.c:29` y `:37` (`sv_cache[id] = buf`). La ficha `D/gdb` (T3)
  muestra que en ejecución los mensajes salen en claro aunque `strings` no los vea.
- *Impacto:* medio para L3. Un volcado de memoria o un `x/s` en gdb recupera los textos
  descifrados sin conocer el esquema, lo que explica por qué el cifrado de cadenas resiste poco
  el análisis dinámico (capítulo 8).
- *Solución futura:* descifrar en un búfer temporal al usarla y borrarlo con `sodium_memzero`
  tras imprimirla.

**M5. Escritura sin `fsync` del directorio y sin bloqueo.**
- *Descripción:* `sv_storage_save` escribe un temporal, hace `fsync` del archivo y `rename`.
- *Evidencia:* `src/storage.c:207` (`fsync` del archivo) y `:369` (`rename`). No hay `fsync`
  del directorio ni `flock`.
- *Impacto:* bajo. Ante un corte de energía justo después del `rename`, el cambio de nombre
  podría no persistir (queda la versión anterior, íntegra). Si dos procesos escriben a la vez,
  gana el último y se pierde la otra entrada, sin corrupción. Es un razonamiento sobre el
  código, no reproducido.
- *Solución futura:* abrir el directorio y hacer `fsync` tras el `rename`, y tomar un `flock`
  exclusivo sobre el archivo durante la sesión de escritura.
