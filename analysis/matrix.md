# Matriz de recuperación (C7)

Generada por `tools/build_matrix.py`. No editar a mano. Porcentaje sobre el máximo posible (2 por objetivo), sin contar `na`.

| herramienta | L0 (B) | L1 (A) | L2 (C) | L3 (D) | L4 (E) | L5p (F) |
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

## Recuperado / perdido / mal interpretado por nivel

Celdas evaluadas (excluye `na`). Recuperado = puntaje 1 o 2; perdido = 0; mal interpretado = objetivo en `misread`.

| nivel | etiqueta | evaluado | recuperado | perdido | mal interpretado |
|---|---|---|---|---|---|
| L0 | B | 73 | 66 | 7 | 0 |
| L1 | A | 72 | 45 | 27 | 0 |
| L2 | C | 71 | 35 | 36 | 0 |
| L3 | D | 71 | 33 | 38 | 0 |
| L4 | E | 71 | 28 | 43 | 0 |
| L5p | F | 67 | 25 | 42 | 0 |
