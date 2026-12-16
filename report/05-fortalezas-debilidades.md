# 5. Fortalezas y debilidades de las herramientas

| Herramienta | Fortalezas | Debilidades |
| --- | --- | --- |
| `file` | Identificación instantánea; delata empaquetado ("no section header") | Sólo alto nivel; no nombra bibliotecas ni inspecciona contenido |
| `readelf` | La más completa en estático: libs, secciones, NX/RELRO, DWARF | Inútil frente a enlazado estático (sin `NEEDED`) y *stripped* (sin símbolos) |
| `objdump` | Desensamblado y flags; llamadas `@plt` revelan cripto en dinámico | Sin símbolos, el flujo no es legible; no resuelve estático |
| `strings` | Recupera comandos y mensajes en claro (L0–L2); rápido | Ciego ante cifrado de cadenas (L3+); mucho ruido |
| `binwalk` | Excelente para empaquetado (entropía, firma UPX) | Falsos positivos sobre datos de alta entropía (libc estática) |
| `Ghidra` | Descompilación legible; reconstruye structs y algoritmos con DWARF | Lento; sin DWARF cae a `FUN_*`; anclaje por cadenas falla si están cifradas |
| `radare2` | Ágil para cabeceras y cadenas; `pdc` útil | `aaa` impracticable en estáticos grandes; sin descompilador potente |
| `gdb` | Instrumentación total; **bypass** reproducible; observa descifrado en vivo | Lo frena el anti-debug (TracerPid); requiere ubicar rutinas si está *stripped* |
| `strace` | Revela rutas, E/S y, de regalo, el anti-debug (TracerPid) | No ve lógica interna ni cadenas; se corta ante el anti-debug |
| `ltrace` | Confirma primitivas de libsodium en vivo | No sirve en estático ni con anti-debug (usa `ptrace`) |

**Lectura transversal:** las herramientas estáticas y de descompilación dominan en L0–L1 y
se degradan con el enlazado estático y el cifrado; las dinámicas son las únicas que superan
el cifrado de cadenas (basta ejecutar) y el *bypass* de licencia, pero caen frente al
anti-debug hasta neutralizarlo.
