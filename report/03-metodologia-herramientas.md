# 3. Metodología y herramientas

## Diseño del experimento

El mismo código de SecVault se compiló en **seis niveles de protección** acumulativos y se
publicó con **etiquetas aleatorias A–F** para evitar el sesgo de saber qué nivel se analiza:

| Nivel | Técnica de hardening |
| --- | --- |
| L0 | Compilación de depuración (`-g -O0`): símbolos y DWARF |
| L1 | `-O2` + `strip` (dinámico, sin símbolos) |
| L2 | L1 + enlazado **estático** |
| L3 | L2 + **cifrado de cadenas** en tiempo de ejecución |
| L4 | L3 + **anti-debug** (TracerPid) + **checksum de integridad** de `.text` |
| L5′ | L4 + `clang -O2` + empaquetado **UPX** |

Cada binario se analizó en orden alfabético de etiqueta, aplicando **doce objetivos de
recuperación** (T1–T12): formato y protecciones, bibliotecas, cadenas y comandos, datos
sensibles, funciones propias, estructuras, primitivas criptográficas, formato del archivo,
algoritmo de licencia, *bypass* de la licencia, flujo del CLI y detección/neutralización de
protecciones. Cada objetivo se puntúa **0** (no recuperado), **1** (parcial), **2**
(completo) o **na** (la herramienta no puede aportar por su naturaleza).

## Herramientas y justificación

Se eligieron diez herramientas estándar, agrupadas en tres familias complementarias:

- **Estáticas (identificación y cadenas):**
  - `file` — identificación rápida del tipo de binario (formato, enlazado, *stripped*).
  - `readelf` — cabeceras, secciones, símbolos dinámicos, protecciones y DWARF.
  - `objdump` — desensamblado y tabla de símbolos.
  - `strings` — extracción de cadenas en claro (comandos, mensajes, magic).
  - `binwalk` — entropía y detección de empaquetado/archivos embebidos.
- **Descompilación:**
  - `Ghidra` — descompilador; reconstrucción de funciones, tipos y algoritmos.
  - `radare2` — análisis, desensamblado y pseudocódigo (`pdc`).
- **Dinámicas (ejecución):**
  - `gdb` — depuración, instrumentación y *bypass* reproducible.
  - `strace` — trazado de llamadas al sistema (E/S, rutas, anti-debug).
  - `ltrace` — trazado de llamadas a biblioteca (uso de libsodium).

La selección cubre los tres ángulos del análisis: **qué es** el binario (estáticas), **qué
hace** su código (descompilación) y **qué ocurre al ejecutarlo** (dinámicas). Esa
complementariedad es la que permite medir el efecto real de cada nivel de hardening.
