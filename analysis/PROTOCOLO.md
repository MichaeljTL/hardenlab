# Protocolo de análisis a ciegas (M3)

Define cómo los roles 3, 4 y 5 analizan los binarios etiquetados de SecVault y registran sus
hallazgos. La forma de cada ficha la fija el contrato **C6** (`docs/CONTRATOS.md`); este protocolo
fija el **procedimiento**: qué herramientas, en qué orden, con qué límites y cómo se registra todo.

## Regla de caja gris

El análisis es de **caja gris**: los analistas ya conocen el diseño general de SecVault por la
propuesta y por `docs/CONTRATOS.md`. Para que la matriz mida a las herramientas y no a la memoria:

- **Solo cuenta lo que muestra la salida de la herramienta** y queda como evidencia (comando, salida
  recortada o captura). Saber algo de antemano no suma puntaje.
- Una afirmación sin evidencia de la herramienta se registra como "no se recuperó nada" para ese
  objetivo.
- Hasta cerrar M3, los roles 3, 4 y 5 **no abren**: `src/`, `tests/`, `tools/keygen.c`,
  `tools/obfuscate.py`, `tools/patch_checksum.py`, ni los PR que los modifican.

## Antes de empezar cada binario

1. Descargar el binario y su `SHA256SUMS` de la Release (`bin-v1` = A–D, `bin-v2` = A–F).
2. Verificar la integridad: `sha256sum -c SHA256SUMS`. El `binary_sha256` de cada ficha debe coincidir
   con ese valor (C6/C7); si no coincide, no se analiza.
3. Anotar la versión de cada herramienta (`<herramienta> --version`) en el campo `tool_version`.

## Orden de los binarios

Se analizan en **orden alfabético de etiqueta: A → B → C → D → E → F**. Como las etiquetas son
aleatorias (la correspondencia etiqueta↔nivel es secreta hasta M4), el efecto de aprendizaje no
favorece siempre a los mismos niveles. El campo `order` de cada ficha registra la posición real en
la que el analista abordó ese binario.

## Orden fijo de herramientas y tiempo máximo

Dentro de cada binario, cada analista corre **sus** herramientas en este orden canónico (el mismo de
la enumeración de C6). El tiempo máximo es por herramienta y binario; alcanzado el límite se registra
lo obtenido hasta ese punto y se pasa a la siguiente.

| Orden | Herramienta | Rol | Tiempo máx. |
| --- | --- | --- | --- |
| 1 | `file`     | 3 | 10 min |
| 2 | `readelf`  | 3 | 20 min |
| 3 | `objdump`  | 3 | 25 min |
| 4 | `strings`  | 3 | 15 min |
| 5 | `binwalk`  | 3 | 10 min |
| 6 | `ghidra`   | 4 | 120 min |
| 7 | `radare2`  | 4 | 90 min |
| 8 | `gdb`      | 5 | 45 min |
| 9 | `strace`   | 5 | 30 min |
| 10 | `ltrace`  | 5 | 30 min |

Los roles trabajan en paralelo; el orden canónico solo fija la secuencia **dentro** de cada rol, para
que las fichas de un mismo binario sean comparables.

## Cómo se registra (contrato C6)

- Un archivo por herramienta y binario: `analysis/<etiqueta>/<herramienta>.md`.
- El front matter YAML lleva: `label`, `tool`, `tool_version`, `config` (opciones distintas de las de
  por defecto, o `default`), `analyst`, `release`, `binary_sha256`, `order`, `time_min`. Los campos
  `scores`, `misread` y `scorer` **los completa el juez en M4 (#19)**, no el analista.
- Por cada objetivo **T1–T12** (tabla en C6) se escribe una sección `## T<k>` con:
  - **Afirmación:** lo que la herramienta permite concluir.
  - **Evidencia:** el **comando exacto** (copiable), la salida recortada y/o la captura.
- **Comandos exactos:** se copian tal cual se ejecutaron, con todas las opciones. Nada de "se usó
  radare2 para ver las funciones"; va el comando y su salida.
- **Capturas:** `analysis/<etiqueta>/img/<herramienta>-T<k>-<desc>.png`. **Cada afirmación positiva
  lleva su captura** (#15). Para salidas de texto, la salida recortada en bloque de código basta.
- Se escribe una sección por objetivo **aunque sea "no se recuperó nada"**: la ausencia de evidencia
  también es un dato para la matriz.

## Objetivos y puntaje

Los objetivos de recuperación **T1–T12** y las anclas de "Puntaje 2 (completo)" están en C6. El
puntaje (`0`/`1`/`2`/`na`) lo asigna el juez en M4; el analista no se autopuntúa. `na` solo cuando la
herramienta no puede aportar a ese objetivo por su naturaleza (p. ej. `binwalk` en T10), justificado
en una línea.

## Calibración con un binario de práctica

Antes de tocar los binarios de SecVault, los **tres analistas** calibran el criterio con un binario de
práctica que **no es SecVault** (por ejemplo, un ELF pequeño compilado aparte o una utilidad del
sistema):

1. Cada analista produce, de forma independiente, una ficha C6 de ese binario con `_plantilla.md`,
   siguiendo este protocolo.
2. Se comparan las tres fichas objetivo por objetivo.
3. Si una ancla de "Puntaje 2" de C6 resulta ambigua o se interpreta distinto, se ajusta su redacción
   en C6 (vía PR del contrato) y se deja constancia de la calibración.

El objetivo es que los tres apliquen las anclas igual antes de que empiece a contar el puntaje real.
