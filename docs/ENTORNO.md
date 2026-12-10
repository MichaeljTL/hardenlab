# Entorno de HardenLab

Los binarios que se publican en las Releases `bin-vN` se construyen **solo** en este entorno, y los
publica el rol 2 (C5). El CI de GitHub Actions corre en Ubuntu como control de calidad y nunca
publica nada.

## Preparación

```sh
sudo tools/setup-kali.sh   # instala las herramientas de la tabla
make doctor                # muestra las versiones y falla si alguna falta
```

## Versiones de referencia

Kali GNU/Linux Rolling **2026.2**, x86_64. Se verificó en WSL2 (kernel
`6.6.114.1-microsoft-standard-WSL2`) el 2026-12-10. La columna "Versión" es la versión del paquete
Debian que muestra `make doctor`.

| Paquete | Versión | Uso |
| --- | --- | --- |
| gcc | 4:16.2.0-1 (gcc 16.2.0) | Compilación de L0–L4 |
| clang | 1:21.1.8-74 | Base de L5 (#13) |
| make | 4.4.1-3 | Build (C5) |
| pkg-config | 2.5.1-4 | Flags de libsodium |
| libsodium-dev | 1.0.22-2 | Argon2id y XChaCha20-Poly1305 |
| python3 | 3.14.8-1 (Python 3.14.10) | `tools/*.py` |
| upx-ucl | 4.2.4-2 | Empaquetado de L5 |
| checksec | 2.6.0-2 | `BUILD-INFO.txt` y verificación de niveles |
| binutils | 2.47.50.20261120-1 | `readelf`, `objdump`, `strings`, `strip` |
| file | 1:5.47-4 | Análisis estático (#15) |
| binwalk | 2.4.3+dfsg1-3 | Análisis estático (#15) |
| ghidra | 12.2+ds-0kali2 | Análisis avanzado (#16) |
| radare2 | 6.0.4+dfsg-1 | Análisis avanzado (#16) |
| gdb | 18.1-3 | Análisis dinámico (#17) |
| gef | 2026.01-0kali2 | Análisis dinámico (#17); se usa con el comando `gef`, que abre gdb con GEF cargado |
| strace | 7.3+ds-1+b1 | Análisis dinámico (#17) |
| ltrace | 0.7.91~git20230705.8eabf68-4+b1 | Análisis dinámico (#17) |
| pandoc | 3.11-1 | Informe (#20) |

## Reglas

- Kali es *rolling*: si `make doctor` muestra una versión distinta de la tabla, se actualiza la tabla
  en un PR antes de construir una Release. Cada `BUILD-INFO.txt` guarda la versión del compilador
  con la que se construyó.
- Las fichas de análisis (C6) registran la versión de la herramienta que se usó (`tool_version`).
- El CI usa la libsodium de Ubuntu (1.0.18). Los parámetros de Argon2id de C1 son valores fijos, y
  coinciden con `crypto_pwhash_OPSLIMIT_INTERACTIVE` (2) y `MEMLIMIT_INTERACTIVE` (64 MiB) tanto en
  1.0.18 como en 1.0.22.
