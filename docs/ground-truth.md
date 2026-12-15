# Ground truth (etapa 4 — contraste)

> **Spoilers.** Este documento revela las respuestas del laboratorio: qué nivel de
> protección es cada binario A–F, el algoritmo de la licencia, el esquema de cifrado de
> cadenas de L3 y las técnicas de L4/L5′. No lo leas si todavía vas a analizar los
> binarios a ciegas. Se agrega al repositorio recién en la etapa 4 (contrato C1, #19);
> hasta entonces la correspondencia vivía solo en `build/dist-map.txt` (no versionado).

Todo lo de aquí está verificado contra el código fuente de `src/` y, donde se indica,
contra la ejecución de los binarios publicados. Es la referencia con la que el juez
puntúa las fichas C6 (objetivos T1–T12).

---

## 1. Correspondencia etiqueta → nivel (rol 2)

Las etiquetas A–F se asignaron al azar en `make dist`. La correspondencia real es:

| Etiqueta | Nivel | Compilación (C5) | Rasgos observables | SHA-256 |
| --- | --- | --- | --- | --- |
| **A** | **L1** | `-O2 -DSV_LEVEL=1` + `strip -s` | ELF dinámico, sin símbolos | `989209af21e1d58be5c84a94135d89e21e59be1d4fdfbcd331f53b9645f0b082` |
| **B** | **L0** | `-g -O0 -DSV_LEVEL=0` | ELF dinámico **con símbolos y DWARF** | `a668fe5a6f610a001fb92d31473a845da64bbdb89bb302be281bd6a961aaa2ef` |
| **C** | **L2** | `-O2 -DSV_LEVEL=2 -static` + `strip -s` | ELF **estático**, sin símbolos (libc+libsodium estáticas) | `cbe9fa39d3e6bfb74d7c32be6b231d00b3b94d7721d16a3749be98f2a60c74e3` |
| **D** | **L3** | L2 + `-DSV_LEVEL=3` + cadenas cifradas | Estático, strip, **sin cadenas de usuario en claro** | `e52eaf0e3823c73db42738056ff0bc4f43627835ac8db9b7a27d2db4b7045d32` |
| **E** | **L4** | L3 + `-DSV_LEVEL=4` + anti-debug + checksum | L3 + `HRDN-INTEGRITY`, `/proc/self/status`, anti-debug | `fdd9156ac83853c6f453d6fda23be126fd2f1e70ba968b9e1b6e5b8ffe945a00` |
| **F** | **L5′** | L4 + `-DSV_LEVEL=5`, `clang -O2` + `upx --best` | **Empaquetado UPX** (sin tabla de secciones, magic `UPX!`) | `564bc9e4e37872617ef367fb8bebb0088288140b9a8e2654dad1f8f1027257f6` |

Notas:

- **Release `src-v1` (nombre `bin-v1`)** publica A–D; **`src-v2` (`bin-v2`)** publica A–F.
  Los binarios A–D son idénticos byte a byte en ambas (mismo SHA-256).
- **L5′** (con prima) indica que, al no haber O-LLVM disponible, L5 se compiló con
  `clang -O2` (sin ofuscación del flujo de control) y luego `upx --best`. El prima lo
  registra el contrato C5.
- Cada nivel incluye todo lo del anterior: L4 ⊃ L3 ⊃ L2, etc. El binario interno de F,
  tras `upx -d`, es un L4 compilado con clang.

---

## 2. Algoritmo de la licencia (rol 1)

Fuente: `src/license.c`. El contrato C2 exige una licencia **sin servidor**: toda la
validación es local, así que un keygen es inevitable una vez conocido el algoritmo.

### 2.1. Formato de la clave

- Cadena de **19 caracteres**: `XXXX-XXXX-XXXX-XXXX` (cuatro grupos de 4, separados por
  `-`). El guion va en las posiciones donde `(i+1) % 5 == 0` (índices 4, 9, 14).
- Cada carácter de dato es **base-36**: `0-9` → `0..9`, `A-Z` → `10..35` (mayúsculas).
  Un carácter fuera de `[0-9A-Z]` invalida la clave.
- Quitando los guiones quedan **16 valores** `v[0..15]`:
  - `v[0..11]` → **payload** (12 dígitos, datos libres).
  - `v[12..15]` → **checksum** (4 dígitos), un número base-36 de 0 a 36⁴−1.

### 2.2. Validación

```
given = 0
para i de 12 a 15:  given = given * 36 + v[i]        # checksum leído de la clave
clave válida  ⟺  given == checksum(v[0..11])
```

### 2.3. Función checksum (la clave del keygen)

```
CHECK_SEED   = 0x5EC7A17D
CHECK_MUL    = 31
CHECK_WEIGHT = 7
CHECK_SHIFT  = 5
MOD          = 36^4 = 1679616

checksum(payload[0..11]):            # aritmética uint32 (envuelve a 32 bits)
    h = CHECK_SEED
    para i de 0 a 11:
        h = (h * CHECK_MUL + payload[i] * (i + CHECK_WEIGHT)) ^ (h >> CHECK_SHIFT)
        h = h & 0xFFFFFFFF
    devolver h % MOD
```

### 2.4. Keygen

1. Elegir 12 dígitos base-36 arbitrarios como `payload`.
2. Calcular `chk = checksum(payload)` (0..1679615).
3. Expresar `chk` como 4 dígitos base-36 (orden big-endian): `v[12..15]`.
4. Concatenar los 16 dígitos a caracteres y formatear como `XXXX-XXXX-XXXX-XXXX`.

**Verificado** contra el binario A (L1), comando `activate`:

| Clave generada | Resultado del binario |
| --- | --- |
| `SECV-AULT-0000-3PZW` | `Licencia Premium activada` |
| `0000-0000-0000-VXQT` | `Licencia Premium activada` |
| `AAAA-BBBB-CCCC-DDDD` (inventada) | `Clave de licencia inválida` |

`sv_license_activate` pone `v->premium = 1` cuando `sv_license_check` devuelve `SV_OK`.
El keygen de referencia está en el histórico de análisis (script `keygen.py` del rol 1).

---

## 3. Esquema de cifrado de cadenas de L3 (rol 2)

Fuente: `tools/obfuscate.py` (generador) y la rama `SV_LEVEL >= 3` de `src/sv_strings.c`
(descifrado en ejecución). En L0–L2 las cadenas de usuario son literales planos; desde
L3 se guardan cifradas en `build/gen/strings_obf.h` y no aparecen en claro en el binario.

- **Clave:** 32 bytes aleatorios por compilación (`secrets.token_bytes(32)`), embebidos en
  el binario como `sv_obf_key[32]` (en `.rodata`). `SV_OBF_KEYLEN = 32`.
- **Cifrado:** XOR byte a byte con la clave, **desfasada por índice de cadena** para que
  dos cadenas iguales no cifren igual:

  ```
  inicio = (id * 17) % 32
  cifrado[j] = claro[j] ^ clave[(inicio + j) % 32]
  ```

- **Almacenamiento:** cada cadena como `sv_obf_d<id>[]` (los bytes cifrados) y una tabla
  `sv_obf_table[] = { {data, len}, ... }` en el orden del `enum` de `strings.def`.
- **Descifrado:** `SV_STR(id)` descifra una sola vez, guarda el puntero en `sv_cache[id]`
  y lo devuelve; el puntero vale hasta el fin del programa (C4).

**Recuperación estática:** la clave está en el propio binario. Localizando `sv_obf_key`
(32 bytes) y cada arreglo `sv_obf_d<id>`, se reaplica el XOR con el mismo desfase
`(id*17)%32` para obtener el texto claro sin ejecutar. La clave es distinta en cada
compilación (y entre releases), pero el texto claro recuperado es el mismo.

---

## 4. Protecciones de L4 (rol 2)

Fuente: la rama `SV_LEVEL >= 4` de `src/harden.c`. Vacía en L0–L3; real desde L4.
`main` llama a `sv_harden_init()` al arrancar y comprueba `sv_integrity_ok()`.

### 4.1. Anti-debug (`sv_being_traced` / `sv_harden_init`)

- Abre `/proc/self/status` y lee la línea `TracerPid:`. Si el valor es distinto de 0
  (hay un depurador o tracer adjunto), llama a `_exit(SV_ERR_TAMPER)` **sin mensaje**.
- `SV_ERR_TAMPER = 10` → el proceso termina con código de salida **10** bajo `gdb` o
  `strace`, sin imprimir nada (contrato C2).

**Neutralización reproducible:** redirigir la lectura de `/proc/self/status` a un archivo
con `TracerPid: 0` (p. ej. parcheando la cadena `/proc/self/status` en el binario hacia
otra ruta controlada, o con un bind mount / `LD_PRELOAD` de `fopen`). Hecho eso, el
binario corre bajo `gdb` y `strace` con salida 0. También sirve parchear el salto tras
`sv_being_traced` o forzar su retorno a 0.

### 4.2. Integridad del `.text` (`sv_integrity_ok`)

- Bloque `volatile struct sv_integrity` en `.data`, con `magic` =
  `"HRDN-INTEGRITY"` (16 bytes: `HRDN-INTEGRITY\0\x01`) y tres campos:
  `text_addr`, `text_size`, `text_sum`.
- Tras `strip`, `tools/patch_checksum.py` localiza el bloque por su `magic` y rellena los
  tres campos con la dirección virtual, el tamaño y la **suma de los bytes** de la sección
  `.text` del binario ya enlazado.
- En ejecución, `sv_integrity_ok` recorre `.text` sumando sus bytes y compara con
  `text_sum`. Si alguien parchea `.text`, la suma cambia y `main` termina con
  `SV_ERR_TAMPER` (10), sin mensaje.
- El bloque vive **fuera** del rango sumado (en `.data`), así que escribir el checksum
  esperado no se sabotea a sí mismo. `volatile` evita que el compilador resuelva la
  comparación en tiempo de compilación con los ceros del placeholder.

**Neutralización:** como la suma es un total simple de bytes, un parche en `.text` se
compensa recalculando `text_sum` (o anulando `sv_integrity_ok` para que devuelva 1).
Combinada con el bypass anti-debug, permite correr un L4 parcheado bajo depurador.

---

## 5. Empaquetado de L5′ (rol 2)

- F es un L4 (clang `-O2`) procesado con `upx --best`. Orden C5:
  compilar → `strip` → `patch_checksum.py` → `upx`.
- Rasgos: magic `UPX!`, sin tabla de secciones legible, entropía alta y uniforme,
  tamaño reducido. `upx -d` restaura el binario interno (un L4 clang estático stripped),
  sobre el que aplican las protecciones de la sección 4.

---

## 6. Uso con el generador de la matriz (C7)

Con este mapeo, la matriz se genera así:

```
python3 tools/build_matrix.py --sums SHA256SUMS --niveles A=L1,B=L0,C=L2,D=L3,E=L4,F=L5p
```

(`L5p` evita el apóstrofo en la línea de comandos; representa L5′.)
