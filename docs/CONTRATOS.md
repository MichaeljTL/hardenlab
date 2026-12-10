# Contratos de HardenLab

Fuente única de verdad de las interfaces entre módulos y entre etapas. Un cambio en este archivo
requiere un PR propio, aprobado por el dueño de cada etapa afectada. Los issues citan los contratos
por su identificador (C1–C8).

```
 Etapa 1: Desarrollo        Etapa 2: Build           Etapa 3: Análisis        Etapa 4: Contraste     Etapa 5: Informe
 src/ (C1–C4)  ──código──▶  Makefile (C5)  ──bin──▶  analysis/<A–F>/ (C6) ──▶ matrix.csv (C7)  ──▶  report/ (C8)
                            Release bin-vN                                   + ground truth
```

## Alcance del análisis: caja gris

Los analistas ya conocen el diseño general de SecVault por la propuesta del equipo y por este archivo
(estructuras, formato `.svlt`, algoritmos). Por eso el análisis es de **caja gris**, y el informe lo
declara así. Para que la matriz siga midiendo a las herramientas y no a la memoria del analista:

- Solo cuenta lo que **muestra la salida de la herramienta** y queda registrado como evidencia (C6).
  Saber algo de antemano no suma puntos.
- Lo que **no** está en este archivo sí es secreto hasta la etapa 4: el algoritmo de la licencia, el
  esquema de ofuscación de L3, las técnicas de L4 y qué etiqueta (A–F) corresponde a qué nivel. Se
  documenta en `docs/ground-truth.md`, que se sube en la etapa 4.
- Los roles 3, 4 y 5 no abren, hasta cerrar la etapa 3: `src/`, `tests/`, `tools/keygen.c`,
  `tools/obfuscate.py`, `tools/patch_checksum.py`, ni los PR que los modifican.

---

## C1. Tipos comunes (`src/sv_common.h`)

Todo módulo devuelve `sv_status`. El CLI usa el mismo valor como código de salida del proceso.

```c
typedef enum {
    SV_OK           = 0,
    SV_ERR_ARG      = 1,   /* argumento inválido o fuera de rango; también error de uso del CLI */
    SV_ERR_IO       = 2,   /* error de lectura/escritura de archivo */
    SV_ERR_FORMAT   = 3,   /* archivo .svlt mal formado o versión desconocida */
    SV_ERR_AUTH     = 4,   /* contraseña maestra incorrecta o archivo alterado (falla el tag AEAD) */
    SV_ERR_CRYPTO   = 5,   /* fallo interno de libsodium (incluye sodium_init) */
    SV_ERR_FULL     = 6,   /* bóveda llena (límite free o premium) */
    SV_ERR_NOTFOUND = 7,   /* sitio no existe */
    SV_ERR_EXISTS   = 8,   /* sitio o archivo ya existe */
    SV_ERR_LICENSE  = 9,   /* clave de licencia inválida */
    SV_ERR_TAMPER   = 10   /* depurador o modificación detectados (solo L4+) */
} sv_status;

#define SV_SITE_MAX     64     /* bytes, incluye '\0' */
#define SV_USER_MAX     64
#define SV_PASS_MAX     128    /* también es el límite de la contraseña maestra */
#define SV_FREE_MAX     10     /* entradas sin licencia */
#define SV_PREMIUM_MAX  128    /* entradas con licencia */
#define SV_KEY_LEN      32     /* crypto_aead_xchacha20poly1305_ietf_KEYBYTES */
#define SV_SALT_LEN     16     /* crypto_pwhash_SALTBYTES */
#define SV_NONCE_LEN    24     /* crypto_aead_xchacha20poly1305_ietf_NPUBBYTES */

/* Parámetros de kdf_id = 1 (Argon2id). Valores fijos, no las macros de libsodium,
   para que un cambio de versión de la biblioteca no vuelva ilegibles los archivos. */
#define SV_KDF_OPSLIMIT 2ULL           /* = OPSLIMIT_INTERACTIVE */
#define SV_KDF_MEMLIMIT 67108864UL     /* 64 MiB = MEMLIMIT_INTERACTIVE */
```

Reglas para todos los módulos:
- Ninguna función imprime nada. Solo `main.c` escribe en stdout o stderr. La única excepción es el
  prompt de `sv_read_secret` (C2).
- Los secretos (claves, contraseñas, texto plano descifrado) viven en memoria de `sodium_malloc` y se
  borran con `sodium_memzero` en todos los caminos de salida, incluidos los de error.
- Se compila sin warnings con `-Wall -Wextra -Werror -std=c11 -D_POSIX_C_SOURCE=200809L`.
- Todo literal visible para el usuario pasa por `SV_STR()` (ver C4) desde el primer commit.

## C2. API de módulos

### `auth.h`: contraseña maestra y derivación de clave
```c
/* Argon2id (crypto_pwhash, ALG_ARGON2ID13) con SV_KDF_OPSLIMIT / SV_KDF_MEMLIMIT. */
sv_status sv_derive_key(const char *master, const uint8_t salt[SV_SALT_LEN],
                        uint8_t key_out[SV_KEY_LEN]);   /* key_out: memoria de sodium_malloc */

/* Lee un secreto. from_stdin == 0: del TTY sin eco, con el prompt en stderr, y restaura el eco
   al terminar. from_stdin != 0: una línea de stdin, sin prompt. Quita '\n' y '\r' finales.
   Línea vacía o de más de cap-1 bytes → SV_ERR_ARG; EOF antes de leer → SV_ERR_IO. */
sv_status sv_read_secret(const char *prompt, int from_stdin, char *out, size_t cap);
```
No hay "verificación de contraseña" aparte. Una contraseña incorrecta se detecta porque falla el
descifrado AEAD y devuelve `SV_ERR_AUTH`. Así no queda en el binario un hash comparable.

### `vault.h`: bóveda en memoria
```c
typedef struct {
    char    site[SV_SITE_MAX];
    char    user[SV_USER_MAX];
    char    pass[SV_PASS_MAX];
    int64_t created_at;          /* epoch UTC, segundos */
} sv_entry;                       /* 264 bytes, comprobado con _Static_assert */

typedef struct {
    uint32_t count;
    uint8_t  premium;            /* 0 = free, 1 = premium */
    sv_entry entries[SV_PREMIUM_MAX];
} sv_vault;

sv_vault       *sv_vault_new(void);                 /* sodium_malloc y en cero; NULL si falla */
void            sv_vault_free(sv_vault *v);         /* sodium_memzero + sodium_free; acepta NULL */
sv_status       sv_vault_add(sv_vault *v, const char *site, const char *user, const char *pass);
const sv_entry *sv_vault_find(const sv_vault *v, const char *site);   /* NULL si no existe */
sv_status       sv_vault_remove(sv_vault *v, const char *site);
uint32_t        sv_vault_capacity(const sv_vault *v); /* SV_FREE_MAX o SV_PREMIUM_MAX */
```
- `sv_vault` es una struct pública: `main.c` recorre `entries[0..count)` directamente para `list`.
- `add` rechaza con `SV_ERR_ARG` los campos vacíos, demasiado largos o con caracteres de control
  (`\t`, `\n`, etc.). También valida duplicados (`SV_ERR_EXISTS`) y capacidad (`SV_ERR_FULL`).
  `add` fija `created_at = time(NULL)`. El sitio distingue mayúsculas de minúsculas.
- `remove` compacta el arreglo, mantiene el orden de inserción y pone en cero el lugar que queda libre.

### `storage.h`: persistencia cifrada
```c
sv_status sv_storage_create(const char *path, const char *master); /* SV_ERR_EXISTS si ya existe */
sv_status sv_storage_load(const char *path, const char *master, sv_vault *out);
sv_status sv_storage_save(const char *path, const char *master, const sv_vault *v);
```
- `create` abre con `O_CREAT | O_EXCL` y modo `0600`. No comprueba antes si el archivo existe.
- `save` genera un salt y un nonce nuevos en cada guardado. Escribe en un temporal del mismo directorio
  creado con `O_EXCL` y modo `0600`, y luego hace `rename()`. Si algo falla, borra el temporal.
- `load` aplica las validaciones de C3. Si devuelve un error, `out` queda en cero.
- Formato exacto en C3.

### `pwgen.h`: generador de contraseñas
```c
#define SV_PW_LOWER   0x1u
#define SV_PW_UPPER   0x2u
#define SV_PW_DIGIT   0x4u
#define SV_PW_SYMBOL  0x8u
#define SV_PW_ALL     0xFu
#define SV_PW_SYMBOLS "!#$%&()*+,-./:;<=>?@[]^_{}~"   /* alfabeto exacto de símbolos */

/* len en [8, SV_PASS_MAX-1]; out con capacidad >= len+1. flags == 0 o con bits fuera de
   SV_PW_ALL → SV_ERR_ARG. Algoritmo: un carácter de cada clase pedida, el resto del alfabeto
   unión, y mezcla Fisher-Yates; todo con randombytes_uniform (sin sesgo). */
sv_status sv_pwgen(char *out, size_t len, unsigned flags);
```

### `license.h`: licencia Premium
```c
/* Formato: XXXX-XXXX-XXXX-XXXX, caracteres [A-Z0-9]. */
sv_status sv_license_check(const char *key);               /* SV_OK o SV_ERR_LICENSE */
sv_status sv_license_activate(sv_vault *v, const char *key); /* pone premium = 1 si la clave es válida */
```
- **El algoritmo del checksum NO se documenta aquí ni en los issues.** El desarrollador lo describe en
  `docs/ground-truth.md`, que se agrega al repositorio recién en la etapa 4. El generador de claves
  válidas (`tools/keygen.c`) se compila aparte, no forma parte de `secvault` y sirve de oráculo en las
  pruebas.
- **Debilidad intencional:** `premium` se guarda dentro del archivo cifrado con la clave del propio
  usuario, y la clave de licencia no se vuelve a validar al cargar. El informe lo declara como
  limitación de una licencia sin servidor.

### `harden.h`: protecciones (solo L4+)
```c
void sv_harden_init(void);   /* anti-debug; con SV_LEVEL < 4 es una función vacía */
int  sv_integrity_ok(void);  /* 1 si el checksum de .text coincide; con SV_LEVEL < 4 siempre 1 */
```
`src/harden.c` existe desde el issue #2 con las dos funciones vacías. Si se detecta un depurador o
una modificación, `main` termina con `SV_ERR_TAMPER` **sin mensaje explicativo**. La técnica concreta
se describe solo en el ground truth.

## C3. Formato de archivo `.svlt` (versión 1)

Todos los enteros van en little-endian.

| Offset | Tamaño | Campo | Valor |
| --- | --- | --- | --- |
| 0 | 4 | magic | `"SVLT"` |
| 4 | 1 | version | `1` |
| 5 | 1 | kdf_id | `1` = Argon2id con `SV_KDF_OPSLIMIT` / `SV_KDF_MEMLIMIT` |
| 6 | 2 | reserved | `0` |
| 8 | 16 | salt | aleatorio |
| 24 | 24 | nonce | aleatorio |
| 48 | 4 | ct_len | longitud del bloque cifrado (incluye el tag de 16 bytes) |
| 52 | ct_len | ciphertext | XChaCha20-Poly1305-IETF |

- AAD = bytes `[0, 52)` de la cabecera, para que no se pueda alterar sin que falle la autenticación.
- Texto plano serializado, campo por campo en little-endian:
  `count:u32 | premium:u8 | reserved:3 | entries[count] × (site 64 | user 64 | pass 128 | created_at i64)`.
  Los bytes que siguen al `'\0'` de cada texto se escriben en cero.

### Validaciones al cargar

Las cotas salen de los límites de C1; no son cuotas nuevas. El analista conoce la contraseña maestra,
así que puede fabricar un archivo con un AEAD válido: el AEAD no reemplaza estas validaciones.

| Momento | Condición | Si no se cumple |
| --- | --- | --- |
| Antes de descifrar | Tamaño del archivo ≥ 52 bytes | `SV_ERR_FORMAT` |
| Antes de descifrar | `magic == "SVLT"`, `version == 1`, `kdf_id == 1`, `reserved == 0` | `SV_ERR_FORMAT` |
| Antes de descifrar | `24 ≤ ct_len ≤ 8 + 128 × 264 + 16` (= 33 816) y tamaño del archivo `== 52 + ct_len` | `SV_ERR_FORMAT` |
| Al descifrar | Tag AEAD válido | `SV_ERR_AUTH` |
| Después de descifrar | `ct_len == 8 + count × 264 + 16`, `count ≤ capacidad según premium`, `premium ∈ {0, 1}` | `SV_ERR_FORMAT` |
| Después de descifrar | Cada texto tiene su `'\0'` dentro de su tamaño | `SV_ERR_FORMAT` |

## C4. CLI y cadenas

### Arranque de `main`
1. `sodium_init()`. Si falla, sale con `SV_ERR_CRYPTO`.
2. `sv_harden_init()`.
3. Si `sv_integrity_ok() == 0`, sale con `SV_ERR_TAMPER` sin mensaje.

### Comandos

`--password-stdin` es una opción global y va antes del comando. Con ella, los secretos se leen de
stdin, una línea cada uno, en el orden de la columna "Secretos". Sin ella, se leen del TTY sin eco.
Nunca se leen de argumentos ni de variables de entorno.

| Comando | Secretos (en orden) | stdout si sale bien |
| --- | --- | --- |
| `secvault init <archivo>` | maestra; en TTY se pide dos veces y deben coincidir (`sodium_memcmp`) | nada |
| `secvault add <archivo> <sitio> <usuario> [--gen <N>] [--no-symbols]` | maestra; contraseña de la entrada (solo sin `--gen`) | nada |
| `secvault get <archivo> <sitio>` | maestra | `usuario\tcontraseña` |
| `secvault list <archivo>` | maestra | una línea por entrada: `sitio\tusuario\tcreated_at`, en orden de inserción, sin cabecera |
| `secvault rm <archivo> <sitio>` | maestra | nada |
| `secvault gen [<N>] [--no-symbols]` | ninguno | la contraseña generada (`N` por defecto: 20) |
| `secvault activate <archivo> <CLAVE>` | maestra | nada |
| `secvault --version` | ninguno | `secvault 1.0` (no indica el nivel) |

- Los datos van a stdout y los mensajes a stderr. El código de salida es el `sv_status`.
- Un comando desconocido o con argumentos de más o de menos sale con `SV_ERR_ARG`.
- `SV_ERR_AUTH` muestra "Contraseña incorrecta o archivo dañado", porque el AEAD no distingue los dos casos.

### Cadenas (`src/strings.def` + `SV_STR`)
```c
/* strings.def — una línea por cadena */
SV_S(MSG_AUTH_FAIL,  "Contraseña incorrecta o archivo dañado")
SV_S(MSG_PREMIUM_OK, "Licencia Premium activada")
```
```c
/* sv_strings.h */
#define SV_S(id, s) id,
typedef enum {
#include "strings.def"
    SV_STR_COUNT
} sv_str_id;
#undef SV_S

const char *SV_STR(sv_str_id id);   /* L0–L2: literal plano; L3+: descifrado en tiempo de ejecución */
```
- El puntero que devuelve `SV_STR` es válido hasta que termina el programa. En L3 cada cadena se
  descifra una sola vez y se guarda.
- Se usa siempre como argumento de un formato: `fprintf(stderr, "%s\n", SV_STR(MSG_AUTH_FAIL))`,
  nunca como formato.
- Ningún módulo escribe literales de texto de usuario directamente en el código. Si una cadena no está
  en `strings.def`, la ofuscación de L3 no la cubre.
- El magic `"SVLT"` no es texto de usuario: no pasa por `SV_STR` y sigue visible en L3 (objetivo T4).

## C5. Contrato de build (Makefile)

| Objetivo | Produce | Flags principales |
| --- | --- | --- |
| `make L0` | `build/L0/secvault` | `-g -O0 -DSV_LEVEL=0` |
| `make L1` | `build/L1/secvault` | `-O2 -DSV_LEVEL=1` + `strip -s` |
| `make L2` | `build/L2/secvault` | `-O2 -DSV_LEVEL=2 -static` + `strip -s` (libsodium y libc estáticas) |
| `make L3` | `build/L3/secvault` | L2 con `-DSV_LEVEL=3` + cadenas cifradas (`tools/obfuscate.py`) |
| `make L4` | `build/L4/secvault` | L3 con `-DSV_LEVEL=4` + anti-debug + checksum de `.text` (`tools/patch_checksum.py`) |
| `make L5` | `build/L5/secvault` | L4 con `-DSV_LEVEL=5`, compilado con O-LLVM, + `upx --best` (opcional) |
| `make all` | L0–L5 | — |
| `make test` | pruebas unitarias e integración | ver abajo |
| `make doctor` | verifica las herramientas de #1 y muestra sus versiones | — |
| `make dist` | `dist/secvault-<A–F>` + `dist/SHA256SUMS` | — |

Todos los objetivos usan además los flags comunes de C1.

- **`make test`:** compila una copia instrumentada (`-O0 --coverage -fsanitize=address,undefined`) en
  `build/test/`. Corre las pruebas unitarias y `tests/cli_test.sh` sobre esa copia, e informa la
  cobertura.
- **Orden de etapas en L4 y L5:** compilar → `strip` → `patch_checksum.py` → (solo L5) `upx`. El valor
  esperado del checksum se guarda en una variable de `.rodata` o `.data`, fuera del rango sumado. La
  verificación se hace en memoria, sobre `.text` ya cargado, así que sigue valiendo después de UPX.
- Cada nivel deja un `build/L<n>/BUILD-INFO.txt` con: commit, versión del compilador, CFLAGS,
  LDFLAGS, tamaño, sha256 del binario final y salida de `checksec`. **No se publica hasta la etapa 4**,
  porque revela los flags.
- **Dónde se construye:** los binarios que se publican se construyen solo en el entorno Kali de #1, y
  los publica el rol 2. El CI (GitHub Actions, Ubuntu) corre `make L0 L1 L2 test` como control de
  calidad y nunca publica.
- **Etiquetas A–F:** `make dist` copia cada nivel con una etiqueta aleatoria. La correspondencia se
  guarda en `build/dist-map.txt` (no versionado) y se transcribe al ground truth en la etapa 4.
- **Releases:** `bin-v1` = A–D (L0–L3) y `bin-v2` agrega E–F (L4–L5); A–D no cambian. Cada Release se
  construye desde un tag del código (`src-v1`, `src-v2`). Entre esos dos tags, en `src/` solo puede
  cambiar código que se compila con `SV_LEVEL ≥ 4`. Se verifica con `git diff src-v1 src-v2 -- src/`.
  Una Release publicada no se modifica.
- Si L5 se construye sin O-LLVM (alternativa de #13), se registra como `L5'` en la matriz y en el informe.
- Todos los niveles deben pasar `tests/cli_test.sh <binario>`. Una protección que rompe la
  funcionalidad no se acepta. El script compara solo el código de salida y stdout, nunca el texto de
  stderr, porque L3 lo cifra.

## C6. Contrato de hallazgos (`analysis/`)

Ruta: `analysis/<etiqueta>/<herramienta>.md`. Capturas en
`analysis/<etiqueta>/img/<herramienta>-T<k>-<desc>.png`.

```yaml
---
label: C                 # etiqueta del binario (A–F)
tool: radare2            # file | readelf | objdump | strings | binwalk | ghidra | radare2 | gdb | strace | ltrace
tool_version: 5.9.8
config: aaa              # opciones de análisis distintas de las de por defecto, o "default"
analyst: <usuario-github>
release: bin-v1
binary_sha256: <debe coincidir con SHA256SUMS de la Release>
order: 1                 # posición de este binario en el orden de análisis del analista
time_min: 90
# Lo completa el juez en la etapa 4 (#19), no el analista:
scores: {T1: 2, T2: 2, T3: 1, T4: 0, T5: 1, T6: 0, T7: 1, T8: 0, T9: na, T10: na, T11: 1, T12: 0}
misread: [T6]            # objetivos donde la herramienta dio un resultado INCORRECTO
scorer: <usuario-github>
---
## T1
Afirmación: …lo que la herramienta permite concluir…
Evidencia: …comando exacto, salida recortada, captura…
```

- El front matter usa un subconjunto simple de YAML: una clave por línea, valores escalares, y solo las
  formas `{k: v, ...}` y `[a, b]`. Se aceptan finales de línea LF y CRLF.
- El analista llena todo menos `scores`, `misread` y `scorer`. Por cada objetivo escribe una sección
  `## T<k>` con su afirmación y su evidencia, aunque sea "no se recuperó nada".
- Los binarios se analizan en orden alfabético de etiqueta (A→F). Como las etiquetas son aleatorias,
  el efecto de aprendizaje no favorece siempre a los mismos niveles.

### Objetivos de recuperación (T1–T12)
| Id | Qué se intenta recuperar | Aspecto del enunciado | Puntaje 2 (completo) |
| --- | --- | --- | --- |
| T1 | Formato, arquitectura, enlazado, protecciones e información de depuración (símbolos, DWARF) | Identificación | Todo lo anterior, correcto |
| T2 | Bibliotecas y dependencias | Identificación | Todas las bibliotecas usadas y su papel |
| T3 | Mensajes de la interfaz y comandos del CLI | Cadenas | ≥ 80 % de las cadenas de `strings.def` y los 8 comandos |
| T4 | Datos sensibles: magic del formato, formato de licencia, rutas | Cadenas | Los tres |
| T5 | Funciones propias y su propósito | Funciones | ≥ 80 % de las funciones propias con su propósito |
| T6 | Estructuras de datos principales (campos y tamaños) | Descompilación | Las dos estructuras con sus campos y tamaños |
| T7 | Primitivas criptográficas usadas | Algoritmos | KDF y cifrado identificados por nombre |
| T8 | Formato del archivo de datos | Estructuras | Todos los campos de la cabecera y del cuerpo |
| T9 | Algoritmo de la licencia | Algoritmos | Un keygen que genera claves aceptadas |
| T10 | Bypass de la licencia | Flujo / dinámico | Premium activado sin clave válida, reproducible |
| T11 | Flujo del CLI (despachador de comandos, decisiones) | Flujo de ejecución | Los 8 comandos y sus decisiones principales |
| T12 | Detección y neutralización de las protecciones (anti-debug, integridad, empaquetado) | Limitaciones | Cada protección detectada y neutralizada |

Puntaje: `0` no recuperado · `1` parcial (algo correcto, menos que la columna "Puntaje 2") ·
`2` completo · `na` la herramienta no puede aportar a ese objetivo por su naturaleza (por ejemplo
`binwalk` en T10). `na` se justifica en una línea y no cuenta en el denominador.

## C7. Matriz (`analysis/matrix.csv`)

La genera `tools/build_matrix.py` (Python 3, solo stdlib) a partir de los archivos de C6, una vez que
el juez completó los puntajes. No se edita a mano.

```
python3 tools/build_matrix.py --sums SHA256SUMS --niveles A=L2,B=L0,C=L3,D=L1,E=L5,F=L4
```

```csv
level,label,tool,tool_version,target,score,misread,release,analyst,scorer,evidence
L3,C,radare2,5.9.8,T6,0,true,bin-v1,usuario,juez,analysis/C/radare2.md#t6
```

- `--sums` es el `SHA256SUMS` descargado de la Release. El script no usa la red.
- `--niveles` es la correspondencia publicada en el ground truth.
- El script también genera `analysis/matrix.md`: una tabla herramientas × niveles con el porcentaje
  obtenido sobre el máximo posible, sin contar los `na`. Esa tabla entra directo al informe.
- El script falla, con código distinto de 0, si un archivo no cumple C6, si falta un objetivo o un
  puntaje, o si el `binary_sha256` no coincide con `--sums`.

## C8. Informe (`report/`)

Se escribe en Markdown y se convierte a PDF con pandoc. Las 9 secciones del enunciado van en el
orden del enunciado, una por archivo: `report/01-introduccion.md` … `report/09-referencias.md`.
Las figuras se toman de `analysis/**/img/` y no se duplican. El informe declara que el análisis es de
caja gris y cuáles son las debilidades intencionales (licencia, C2).
