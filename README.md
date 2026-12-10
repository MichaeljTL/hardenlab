# HardenLab

¿Cuánto recupera cada herramienta de ingeniería inversa de Kali según el nivel de protección de un
binario? HardenLab responde con una matriz herramientas × niveles medida sobre **SecVault**, un
gestor de secretos en C con libsodium, compilado en 6 niveles de protección (L0–L5).

Trabajo Final de *Tópicos en Ciberseguridad*, UNSA, Escuela Profesional de Ciencia de la Computación.

## Estructura

| Carpeta | Contenido | Etapa |
| --- | --- | --- |
| `src/` | Código de SecVault | 1. Desarrollo |
| `tests/` | Pruebas unitarias y de integración | 1. Desarrollo |
| `tools/` | Scripts de build, ofuscación, keygen y matriz | 2. Build |
| `build/`, `dist/` | Binarios generados (no se versionan) | 2. Build |
| `analysis/` | Hallazgos por nivel y herramienta, y la matriz | 3–4. Análisis y contraste |
| `report/` | Informe en Markdown y su PDF | 5. Informe |
| `docs/` | Enunciado, contratos y plan | — |

## Documentos clave

- [Enunciado](docs/Trabajo-Final-ALT.md)
- [Contratos entre módulos y etapas](docs/CONTRATOS.md)
- [Plan de issues](docs/PLAN-ISSUES.md)
- [Entorno Kali y versiones de referencia](docs/ENTORNO.md)

## Regla de análisis a ciegas (caja gris)

Hasta cerrar la etapa 3, los analistas (roles 3, 4 y 5) **no abren** `src/`, `tests/`,
`tools/keygen.c`, `tools/obfuscate.py` ni `tools/patch_checksum.py`. Trabajan con los binarios de las
Releases `bin-vN`, identificados con etiquetas A–F. El alcance exacto está en
[CONTRATOS.md](docs/CONTRATOS.md#alcance-del-análisis-caja-gris).
