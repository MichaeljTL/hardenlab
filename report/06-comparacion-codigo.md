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
| L2 | C | 71 | 35 | 36 | 0 |
| L3 | D | 71 | 33 | 38 | 0 |
| L4 | E | 71 | 28 | 43 | 0 |
| L5′ | F | 67 | 25 | 42 | 0 |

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
