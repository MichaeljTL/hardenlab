# 4. Resultados del análisis

Esta sección presenta, por herramienta, un ejemplo representativo de lo recuperado, con una
captura de la salida real y la descripción de la información obtenida. El detalle objetivo
por objetivo de los seis binarios está en `analysis/<etiqueta>/<herramienta>.md` y resumido
en la matriz de §6.

## 4.1. `file`

![file sobre F (L5′): el "no section header" delata el empaquetado](analysis/F/img/file.png)

`file` identifica en una línea formato, arquitectura y enlazado. En F revela el síntoma del
empaquetado UPX: *"no section header"*. En el resto distingue dinámico/estático y *stripped*.

## 4.2. `readelf`

![readelf sobre B (L0): bibliotecas NEEDED y secciones DWARF](analysis/B/img/readelf.png)

`readelf` es la herramienta estática más productiva: nombra las bibliotecas
(`libsodium.so.26`, `libc.so.6`), expone NX/RELRO y, en L0, las secciones `.debug_*` y
`.symtab` con todas las funciones propias. En los niveles estáticos pierde los `NEEDED`.

## 4.3. `objdump`

![objdump -f sobre A (L1): formato y flags del ELF](analysis/A/img/objdump.png)

`objdump` aporta formato y, sobre binarios con símbolos, el desensamblado con nombres. En
los *stripped* lista 0 funciones propias, pero sus llamadas `@plt` revelan las primitivas de
libsodium en los binarios dinámicos.

## 4.4. `strings`

![strings sobre C (L2): los 8 comandos y los mensajes en claro](analysis/C/img/strings.png)

En L0–L2 `strings` recupera los ocho comandos y los mensajes del CLI en claro, incluidos los
acentuados. A partir de L3 las cadenas de usuario están cifradas y ya no aparecen: su
**ausencia** es, en sí misma, un indicio de ofuscación.

## 4.5. `binwalk`

![binwalk sobre F (L5′): entropía alta y copyright de UPX](analysis/F/img/binwalk.png)

`binwalk` brilla en la detección de empaquetado: en F encuentra entropía alta y uniforme y
el copyright de **UPX 4.24**. En los demás, la entropía baja confirma binarios no empaquetados.
Su debilidad es el escaneo de firmas sobre binarios estáticos: en C, D y E (L2–L4) reporta una
"clave PGP", "imágenes ESP32" y, en C, un "JBOOT header" que **no existen** en SecVault (son
bytes de la libc y libsodium enlazadas). El juez los registró como `misread` en T12; ver 6.2.

## 4.6. `Ghidra`

![Ghidra (analyzeHeadless) sobre B: descompilación de la licencia](analysis/B/img/ghidra.png)

Sobre L0 (con DWARF) Ghidra reconstruye estructuras con campos y tamaños y **descompila el
algoritmo de licencia completo**, suficiente para escribir un keygen. Al subir el nivel
(*strip*, estático, cifrado) su rendimiento cae drásticamente.

## 4.7. `radare2`

![radare2 sobre B: pseudocódigo de sv_license_check](analysis/B/img/radare2.png)

`radare2` confirma el mismo algoritmo de licencia vía `pdc`. Sobre los binarios estáticos, el
análisis completo (`aaa`) excede el presupuesto de tiempo (>240 s), por lo que se usan
comandos ligeros (`iI`, `izz`, `ii`).

## 4.8. `gdb`

![gdb: bypass de la licencia en B ("Licencia Premium activada")](analysis/B/img/gdb.png)

`gdb` logra el **bypass reproducible** de la licencia: forzando el retorno de
`sv_license_check` a `SV_OK`, el programa activa Premium con una clave inválida. Es el
objetivo T10 cumplido de forma verificable.

## 4.9. `strace`

![strace sobre E (L4): anti-debug por /proc/self/status y salida 10](analysis/E/img/strace.png)

`strace` evidencia el anti-debug de L4: el proceso abre `/proc/self/status`, detecta el
trazador y termina con **código 10 (TAMPER)**. También revela rutas y E/S del archivo de
bóveda en los niveles sin anti-debug.

## 4.10. `ltrace`

![ltrace sobre B: uso de libsodium en ejecución](analysis/B/img/ltrace.png)

`ltrace` confirma en vivo el uso de **libsodium** (`sodium_init`, `crypto_pwhash`, el AEAD).
No funciona sobre binarios estáticos (sin `.dynsym`) ni sobre los que tienen anti-debug.
