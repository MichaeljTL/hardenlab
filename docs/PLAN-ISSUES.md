# Plan de issues de HardenLab (aprobado el 2026-12-10)

Son 21 issues en 6 milestones. Cada issue indica su rol, sus dependencias, el contrato que
consume o produce (ver [CONTRATOS.md](CONTRATOS.md)) y sus criterios de aceptación. Los issues de
GitHub se crearon a partir de este archivo. Si un criterio cambia, se actualizan este archivo y el
issue en el mismo PR.

## Dependencias

| Issue | Depende de |
| --- | --- |
| #1 Entorno Kali | — |
| #2 Contratos base, esqueleto de build y CI | — |
| #3 auth | #2 |
| #4 vault | #2 |
| #5 storage | #3, #4 |
| #6 pwgen | #2 |
| #7 license | #2, #4 |
| #8 CLI | #3, #4, #5, #6, #7 |
| #9 Pruebas y cobertura | #3–#8 |
| #10 Niveles L0–L2 y dist | #1, #9 |
| #11 L3 y Release `bin-v1` | #10 |
| #12 L4 | #11 |
| #13 L5 y Release `bin-v2` | #12 |
| #14 Protocolo de análisis | — (en paralelo con M1) |
| #15, #16, #17 Análisis | #14 + `bin-v1` (A–D); E–F cuando exista `bin-v2` |
| #18 Generador de la matriz | #14 |
| #19 Contraste | #15, #16, #17, #18 |
| #20 Informe | #19 |
| #21 Exposición | #20 |

Ruta crítica: #2 → #3/#4 → #5 → #8 → #9 → #10 → #11 → #15–#17 → #19 → #20 → #21.

## Convenciones comunes (Definition of Done)

- Una rama por issue, `feat/<n>-<slug>` o `docs/<n>-<slug>`, y PR con `Closes #n`.
- Conventional Commits (`feat:`, `fix:`, `docs:`, `test:`, `chore:`).
- Cada PR lo revisa al menos 1 persona que no sea su autor, y el CI debe estar en verde. El CI existe
  desde #2, así que esto vale para todos los PR de M1.
- Código C: flags comunes de C1, pruebas del módulo incluidas y cobertura ≥ 80 % según `make test`.
- **Regla de análisis a ciegas (caja gris, ver CONTRATOS.md):** hasta cerrar M3, los roles 3, 4 y 5
  no abren `src/`, `tests/`, `tools/keygen.c`, `tools/obfuscate.py`, `tools/patch_checksum.py`, ni
  los PR que los modifican. Sí pueden usar `tools/setup-kali.sh` y `tools/build_matrix.py`.

## Etiquetas

`etapa:0-prep` · `etapa:1-dev` · `etapa:2-build` · `etapa:3-analisis` · `etapa:4-contraste` · `etapa:5-informe`
`rol:1-dev` · `rol:2-build` · `rol:3-estatico` · `rol:4-avanzado` · `rol:5-dinamico`
`prioridad:P0` (bloquea a otros) · `prioridad:P1` · `prioridad:P2` · `alcance:extendido` (L4–L5)

---

## M0. Preparación

### #1 Entorno Kali reproducible
- **Rol:** 2 · **Prioridad:** P0 · **Depende de:** —
- **Produce:** `tools/setup-kali.sh` y `docs/ENTORNO.md`.
- **Aceptación:**
  - [ ] El script instala gcc, clang, make, libsodium-dev, python3, upx-ucl, checksec, ghidra,
        radare2, gdb + GEF, binwalk, strace, ltrace y pandoc.
  - [ ] `docs/ENTORNO.md` fija la versión de Kali y de cada herramienta. Ese es el único entorno en el
        que se construyen los binarios publicados (C5).
  - [ ] `make doctor` (que llega con #2) muestra las versiones y falla si alguna falta.

### #2 Contratos base, esqueleto de build y CI
- **Rol:** autor 1, revisor 2 · **Prioridad:** P0 · **Depende de:** —
- **Produce:**
  - `src/sv_common.h` (C1, con `_Static_assert` de tamaños y constantes de libsodium).
  - `src/strings.def` + `src/sv_strings.h/.c` con `SV_STR` en modo plano (C4).
  - Los headers de C2 con sus prototipos y `src/harden.c` con las dos funciones vacías.
  - `Makefile` con `L0`, `test` y `doctor`.
  - GitHub Actions (Ubuntu + libsodium-dev) que corre `make L0 test`.
- **Aceptación:**
  - [ ] Los headers compilan solos (`#include` de cada uno en un `.c` vacío) con los flags de C1.
  - [ ] Los `_Static_assert` pasan: `sizeof(sv_entry) == 264` y `SV_KEY_LEN`, `SV_SALT_LEN` y
        `SV_NONCE_LEN` iguales a sus constantes de libsodium.
  - [ ] `SV_STR(id)` devuelve el literal en L0–L2.
  - [ ] El CI corre en verde con un `main.c` mínimo.

## M1. Desarrollo de SecVault (rol 1)

### #3 Módulo `auth`: contraseña maestra y Argon2id
- **Contrato:** C2 `auth.h` · **Depende de:** #2 · **P0**
- **Aceptación:**
  - [ ] `sv_derive_key` usa `crypto_pwhash` con `ALG_ARGON2ID13`, `SV_KDF_OPSLIMIT` y `SV_KDF_MEMLIMIT`.
  - [ ] La misma contraseña con el mismo salt da la misma clave, y otro salt da otra clave (test).
  - [ ] Una contraseña vacía o `NULL`, o un salt o `key_out` `NULL`, devuelven `SV_ERR_ARG`.
  - [ ] `sv_read_secret` con stdin: quita `\n` y `\r\n`. Una línea vacía o de más de `cap-1` bytes
        da `SV_ERR_ARG`. EOF da `SV_ERR_IO`. En TTY, el eco se restaura al terminar.

### #4 Módulo `vault`: bóveda en memoria
- **Contrato:** C2 `vault.h` · **Depende de:** #2 · **P0**
- **Aceptación:**
  - [ ] Los tests cubren `add`, `find` y `remove`, los duplicados, las longitudes en el límite (63/64
        y 127/128) y la capacidad 10/128 según `premium`.
  - [ ] Los campos vacíos o con caracteres de control dan `SV_ERR_ARG`.
  - [ ] `remove` en la primera, la del medio y la última posición mantiene el orden y deja en cero
        el lugar liberado.
  - [ ] `sv_vault_new` devuelve la memoria en cero, y `sv_vault_free(NULL)` no falla.

### #5 Módulo `storage`: archivo `.svlt`
- **Contrato:** C2 `storage.h` + C3 · **Depende de:** #3, #4 · **P0**
- **Aceptación:**
  - [ ] El ida y vuelta `create → save → load` conserva todas las entradas, incluidas 128 con premium.
  - [ ] Con una contraseña incorrecta, o con 1 byte alterado en `salt`, `nonce` o el cuerpo, devuelve
        `SV_ERR_AUTH`.
  - [ ] Cada fila de la tabla "Validaciones al cargar" de C3 tiene su test. Entre otros casos:
        archivo de menos de 52 bytes, `ct_len` = 0, 33 817 y 0xFFFFFFFF, archivo truncado, bytes de
        más, `count` mayor que la capacidad, texto sin `'\0'`.
  - [ ] Cuando `load` falla, `out` queda en cero.
  - [ ] `create` sobre un archivo existente da `SV_ERR_EXISTS`.
  - [ ] Dos guardados seguidos dan nonces distintos.
  - [ ] El archivo queda con permisos `0600` con cualquier umask, y no queda ningún temporal ni
        después de un guardado exitoso ni después de uno fallido.

### #6 Módulo `pwgen`: generador de contraseñas
- **Contrato:** C2 `pwgen.h` · **Depende de:** #2 · **P1**
- **Aceptación:**
  - [ ] Las longitudes 7 y 128 devuelven `SV_ERR_ARG`, y las longitudes 8 y 127 funcionan.
  - [ ] `flags == 0` y `flags` con bits fuera de `SV_PW_ALL` devuelven `SV_ERR_ARG`.
  - [ ] Cada clase pedida aparece al menos una vez, incluso con `len = 8` y las 4 clases.
  - [ ] Sin `SV_PW_SYMBOL` no aparece ningún símbolo. Con él, solo los de `SV_PW_SYMBOLS`.

### #7 Módulo `license` + `tools/keygen`
- **Contrato:** C2 `license.h` · **Depende de:** #2, #4 · **P1**
- **Aceptación:**
  - [ ] Valida el formato `XXXX-XXXX-XXXX-XXXX` y el checksum propio. `NULL`, longitud distinta de 19,
        minúsculas y guiones mal puestos se rechazan.
  - [ ] `tools/keygen` genera claves que `sv_license_check` acepta (test con 100 claves).
  - [ ] Para esas 100 claves se prueban todas sus variantes con un carácter cambiado. Si alguna es
        aceptada, queda documentada como colisión en el ground truth.
  - [ ] `activate` con una clave inválida no cambia `premium`.
  - [ ] **El algoritmo se describe solo en `docs/ground-truth.md`**, en un commit aparte que se sube en M4.
        La descripción del PR no lo explica.

### #8 CLI `main.c`
- **Contrato:** C4 · **Depende de:** #3, #4, #5, #6, #7 · **P0**
- **Aceptación:**
  - [ ] El arranque sigue el orden de C4: `sodium_init`, después `sv_harden_init`, después `sv_integrity_ok`.
  - [ ] Implementa los 8 comandos de la tabla de C4 con sus formatos exactos de salida.
  - [ ] `--password-stdin` lee los secretos en el orden de la tabla. En TTY, `init` pide la maestra dos veces.
  - [ ] El código de salida es `sv_status` en todos los caminos, y un error de uso da `SV_ERR_ARG`.
  - [ ] Ningún literal de texto queda fuera de `strings.def`.

### #9 Pruebas y cobertura
- **Depende de:** #3–#8 · **P1**
- **Produce:** `tests/unit/*.c` (mini framework `tests/sv_test.h`) y `tests/cli_test.sh <binario>`.
- **Aceptación:**
  - [ ] `make test` compila la copia instrumentada de C5 (cobertura + ASan/UBSan) y corre las pruebas
        unitarias y `cli_test.sh` sin errores de los sanitizers.
  - [ ] Cobertura de líneas ≥ 80 % en `src/`, sin contar `harden.c`.
  - [ ] `cli_test.sh` recibe la ruta del binario y compara solo el código de salida y stdout (C5).
  - [ ] `cli_test.sh` cubre al menos un caso por cada código de salida de C1 que existe en L0–L3.
        `SV_ERR_TAMPER` (10) solo existe desde L4: sus casos los agrega #12.

## M2. Build y hardening (rol 2)

### #10 Niveles L0–L2 y `dist`
- **Contrato:** C5 · **Depende de:** #1, #9 · **P0**
- **Aceptación:**
  - [ ] `make L0 L1 L2 all dist clean` funcionan, y cada nivel genera su `BUILD-INFO.txt`.
  - [ ] `file` y `checksec` muestran la diferencia esperada: L0 con símbolos y debug, L1 sin
        símbolos, L2 estático.
  - [ ] `make dist` asigna las etiquetas aleatorias y deja la correspondencia en `build/dist-map.txt`.
  - [ ] El CI pasa a correr `make L0 L1 L2 test`, y `cli_test.sh` pasa sobre L0, L1 y L2.

### #11 L3: ofuscación de cadenas y Release `bin-v1`
- **Contrato:** C4 (`SV_STR`), C5 · **Depende de:** #10 · **P1**
- **Produce:** `tools/obfuscate.py`, que lee `strings.def` y genera `build/gen/strings_obf.h`.
- **Aceptación:**
  - [ ] `cli_test.sh` comprueba, para cada cadena de `strings.def`, que no aparece en el binario L3
        (`grep -a -F`) y que sí aparece en L2. La comprobación en L2 evita un falso verde.
  - [ ] `cli_test.sh` pasa sobre L3.
  - [ ] La clave y el esquema de cifrado se documentan solo en el ground truth.
- **Hito:** se crea el tag `src-v1`, se construye en Kali y se publica la Release `bin-v1` con A–D.
  Los analistas pueden empezar.

### #12 L4: anti-debug y checksum de integridad
- **Contrato:** C2 `harden.h`, C5 · **Depende de:** #11 · **P2** · `alcance:extendido`
- **Produce:** el código de `src/harden.c` y `tools/patch_checksum.py`, con el orden de etapas de C5.
- **Aceptación:**
  - [ ] `gdb -batch -ex run --args <bin> --version` y `strace -f <bin> --version` terminan con código 10.
  - [ ] Una copia del binario con 1 byte cambiado dentro de `.text` termina con código 10, y el binario
        sin tocar termina con 0. Estas comprobaciones se hacen en `cli_test.sh`.
  - [ ] `cli_test.sh` pasa sobre L4 ejecutado sin depurador.

### #13 L5: O-LLVM + UPX y Release `bin-v2`
- **Contrato:** C5 · **Depende de:** #12 · **P2** · `alcance:extendido`
- **Aceptación:**
  - [ ] Hay un spike de máximo 1 día para compilar un fork mantenido de O-LLVM. Si falla,
        L5 = clang -O2 + UPX, y se registra como `L5'` (C5).
  - [ ] `upx -t` valida el empaquetado, y `cli_test.sh` pasa sobre L5.
- **Hito:** se crea el tag `src-v2`, se verifica que `git diff src-v1 src-v2 -- src/` solo cambie código
  de `SV_LEVEL ≥ 4` y se publica la Release `bin-v2` con E–F.

## M3. Análisis a ciegas (roles 3, 4 y 5)

M3 se puede cerrar solo con A–D. E y F se analizan si `bin-v2` se publica a tiempo.

### #14 Protocolo de análisis y plantilla de hallazgos
- **Rol:** 5 · **Contrato:** produce C6 · **Depende de:** — (se hace en paralelo con M1) · **P0**
- **Produce:** `analysis/PROTOCOLO.md` y `analysis/_plantilla.md`.
- **Aceptación:**
  - [ ] Define el orden fijo de herramientas para cada binario, el orden A→F de los binarios y el tiempo
        máximo por herramienta y binario.
  - [ ] Define cómo se registran los comandos exactos, las versiones y las capturas.
  - [ ] Explica la caja gris: solo cuenta la evidencia de la herramienta.
  - [ ] Los 3 analistas analizan un binario de práctica (no SecVault), comparan sus fichas y ajustan las
        anclas de "Puntaje 2" de C6 si hace falta.

### #15 Análisis estático básico
- **Rol:** 3 · **Herramientas:** file, readelf, objdump, strings, binwalk · **Depende de:** #14 + Release
- **Aceptación:**
  - [ ] Hay un archivo C6 por herramienta y binario publicado: 5 × 4 con `bin-v1` y 5 × 6 con `bin-v2`.
  - [ ] Cada objetivo tiene su afirmación y su evidencia, y cada afirmación positiva tiene su captura.

### #16 Análisis avanzado: Ghidra y radare2
- **Rol:** 4 · **Depende de:** #14 + Release
- **Aceptación:**
  - [ ] Hay un archivo C6 por herramienta y binario publicado (2 × 4 o 2 × 6).
  - [ ] Para T6 se reconstruyen las estructuras como `struct` en C, tal como las recupera la herramienta.
  - [ ] Se incluye un pseudocódigo comentado de la validación de licencia, o la evidencia de por qué no
        se pudo recuperar.

### #17 Análisis dinámico: GDB, strace, ltrace
- **Rol:** 5 · **Depende de:** #14 + Release
- **Aceptación:**
  - [ ] Hay un archivo C6 por herramienta y binario publicado (3 × 4 o 3 × 6).
  - [ ] Hay una demostración reproducible de T10, como script de GDB o binario parcheado.
  - [ ] En los binarios con protecciones se documenta la detección y el intento de neutralizarlas (T12).

## M4. Contraste

### #18 Generador de la matriz
- **Rol:** 3 · **Contrato:** consume C6 y produce C7 · **Depende de:** #14 · **P1**
- **Produce:** `tools/build_matrix.py` y `tools/test_build_matrix.py`.
- **Aceptación:**
  - [ ] El script implementa la interfaz de C7 (`--sums`, `--niveles`) y genera `matrix.csv` y `matrix.md`.
  - [ ] Valida C6 y falla con código ≠ 0 en estos casos:
        - campos faltantes;
        - `tool` desconocido;
        - objetivo faltante, duplicado o T13;
        - puntaje fuera de `{0, 1, 2, na}`;
        - sha256 que no coincide;
        - front matter sin cerrar.
  - [ ] Acepta archivos con CRLF, y la salida es la misma en dos ejecuciones seguidas.
  - [ ] Los tests (`unittest`) llevan sus fichas de ejemplo dentro del propio archivo de test.

### #19 Contraste con el código fuente
- **Rol:** juez = 1 (código) y 2 (L3–L5) · **Depende de:** #15, #16, #17, #18
- **Aceptación:**
  - [ ] Se sube `docs/ground-truth.md`. El rol 1 escribe el algoritmo de licencia y el rol 2 el esquema
        de L3, las técnicas de L4 y la correspondencia de etiquetas A–F.
  - [ ] El juez completa `scores`, `misread` y `scorer` en cada ficha C6, comparando con el ground truth.
  - [ ] Un segundo juez vuelve a puntuar 1 de cada 6 fichas, y las diferencias se discuten y anotan.
  - [ ] Se corre `build_matrix.py`, y hay una tabla "recuperado / perdido / mal interpretado" por nivel.

## M5. Informe y exposición

### #20 Informe PDF
- **Rol:** 5 coordina; cada rol escribe su sección · **Contrato:** C8 · **Depende de:** #19
- **Aceptación:**
  - [ ] Las 9 secciones del enunciado están en `report/01…09-*.md`.
  - [ ] `make report` genera `report/HardenLab.pdf` con pandoc.
  - [ ] Cada herramienta tiene al menos 1 captura, y la tabla de `matrix.md` está incluida.
  - [ ] Se declaran la caja gris y las debilidades intencionales (C2, C8).
  - [ ] La sección 7 (dificultades) incluye los procedimientos que fallaron.

### #21 Exposición de 10 minutos
- **Rol:** todos · **Depende de:** #20
- **Aceptación:**
  - [ ] Hay diapositivas y un guion con los minutos asignados a cada uno de los 5 integrantes.
  - [ ] Hay una demo grabada como respaldo (bypass sobre L0 frente al intento sobre el nivel más protegido).
  - [ ] Se hace un ensayo cronometrado de 10 minutos o menos.
