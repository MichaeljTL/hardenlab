# Segundo juez — re-puntaje de control (#19)

El contrato de #19 pide que un segundo juez vuelva a puntuar **1 de cada 6 fichas**
(10 de 60) y que las diferencias con el primer juez se discutan y anoten.

## Salvedad de independencia

En este proyecto una sola persona hace de analista y de juez, así que el "segundo juez"
no es independiente en sentido estricto. Para que el control tenga valor, el re-puntaje se
hizo **a ciegas del primer puntaje**: se releyó cada ficha y el ground truth y se asignó
0/1/2/na de nuevo, y recién después se compararon los resultados. Queda documentado como
una verificación de consistencia del rubro, no como un acuerdo entre dos personas.

## Muestra (1 de cada 6)

Se tomó una ficha por nivel para las seis etiquetas, más cuatro de herramientas de alto
valor, cubriendo las tres familias (estática, descompilación, dinámica):

| # | Ficha | Nivel |
| --- | --- | --- |
| 1 | `B/readelf` | L0 |
| 2 | `B/gdb` | L0 |
| 3 | `A/ghidra` | L1 |
| 4 | `A/strace` | L1 |
| 5 | `C/strings` | L2 |
| 6 | `D/gdb` | L3 |
| 7 | `D/ghidra` | L3 |
| 8 | `E/gdb` | L4 |
| 9 | `E/strace` | L4 |
| 10 | `F/strings` | L5′ |

## Resultado

De las **120 celdas** re-evaluadas (10 fichas × 12 objetivos), el segundo pase coincidió
con el primero en **116**. Las 4 diferencias caen todas en el mismo eje subjetivo: el
límite entre `na` y `0` para herramientas dinámicas en objetivos fuera de su foco.

| Ficha | Objetivo | 1.er juez | 2.º juez | Discusión y resolución |
| --- | --- | --- | --- | --- |
| `B/gdb` | T7 | `0` | `na` | gdb *podría* parar en `crypto_pwhash`, pero no es su rol (lo cubre `ltrace`). Discutible. **Se mantiene `0`** (criterio estricto: la primitiva no se recuperó aunque la herramienta podía). |
| `B/readelf` | T6 | `2` | `1` | El DWARF contiene el layout completo, pero la ficha señala el volcado sin extraer campo a campo. **Se mantiene `2`**: el objetivo es recuperable con la herramienta y el ground truth coincide. |
| `E/strace` | T8 | `0` | `na` | El anti-debug mata el proceso antes de la E/S del vault, así que strace no llega a observar el formato. **Se mantiene `0`**: es una pérdida real causada por la protección, no una incapacidad por naturaleza. |
| `E/strace` | T11 | `0` | `na` | Mismo motivo que T8 (flujo cortado por el anti-debug). **Se mantiene `0`**. |

## Lectura

- El acuerdo es del **97 %** (116/120); ninguna diferencia cambia un `misread`, ni mueve
  una celda entre familias (p. ej. de recuperado a perdido en un objetivo central).
- Todas las diferencias son `0` ↔ `na`, es decir, si una celda cuenta o no en el
  denominador. Afectan el porcentaje de una herramienta en unos puntos, pero **no alteran
  la tendencia** de la matriz: la recuperación cae de forma monótona de L0 a L5′.
- Se adoptó de forma uniforme el criterio **estricto** (`0` cuando la herramienta podría
  aportar pero no recuperó; `na` solo cuando no puede por naturaleza), para no inflar los
  porcentajes de las herramientas dinámicas.

Conclusión: el rubro es estable; la única fuente de variación entre jueces es el límite
`0`/`na` en herramientas dinámicas, y se resolvió fijándolo por escrito.

## κ de Cohen (#20, hallazgo H3)

El acuerdo simple se infla cuando abundan los `0` y los `na` (44 y 29 de las 120 celdas del
primer juez). Por eso se calcula también el κ de Cohen nominal sobre las mismas 120 celdas, con
`python3 tools/kappa.py`. El script reconstruye los puntajes del segundo pase a partir de las
fichas y de la tabla de diferencias de arriba:

```
κ de Cohen (intra-evaluador): 0.953
acuerdo simple: 116/120 = 96.7 %
distribución 1.er juez: {'0': 44, '1': 35, '2': 12, 'na': 29}
```

**Limitación declarada.** Es un κ **intra-evaluador**: mide la estabilidad del rubro aplicado dos
veces por la misma persona, no el acuerdo entre dos jueces independientes. Para obtener ese
segundo valor, `python3 tools/kappa.py --kit <dir>` genera un kit a ciegas: las 10 fichas sin
`scores`, `misread` ni `scorer`, y una planilla CSV en blanco.

**Evaluación independiente (#20).** Un segundo integrante completó esa planilla de forma
independiente y a ciegas del primer puntaje (incluida como `analysis/segundo-juez-planilla.csv`).
`python3 tools/kappa.py --csv analysis/segundo-juez-planilla.csv` da el **κ entre evaluadores =
0,685**, acuerdo simple 93/120 = 77,5 %. De las 27 discrepancias, 24 son de un grado en los
límites `0`/`na` (13 casos) y `1`/`2` (11 casos); solo 3 cruzan recuperado/perdido (`D/ghidra` T2,
`C/strings` T12, `D/ghidra` T4) y ninguna cambia un `misread`. Es un acuerdo substancial, menor
que el κ intra-evaluador, como corresponde al comparar dos personas en vez de una consigo misma.
