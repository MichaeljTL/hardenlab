#!/usr/bin/env python3
"""Acuerdo entre dos puntajes de la muestra del segundo juez (#19, hallazgo H3 de #20).

Primer juez: los `scores` de las fichas C6. Segundo juez: los mismos, salvo las diferencias de la
tabla de `analysis/segundo-juez.md`, o una planilla CSV (`ficha,objetivo,puntaje`) completada por un
evaluador independiente con el kit a ciegas (`--kit`).

Solo biblioteca estándar. Uso:
    python3 tools/kappa.py                       # κ intra-evaluador (segundo-juez.md)
    python3 tools/kappa.py --csv planilla.csv    # κ entre evaluadores
    python3 tools/kappa.py --csv analysis/segundo-juez-planilla-60.csv  # κ de las 60 fichas
    python3 tools/kappa.py --kit build/kit-juez  # kit a ciegas (muestra de control, 10)
    python3 tools/kappa.py --kit build/kit-60 --all  # kit a ciegas de las 60 fichas
"""
from __future__ import annotations

import argparse
import csv
import os
import re
import sys
from collections import Counter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from build_matrix import TARGETS, parse_front_matter, parse_mapping  # noqa: E402

SAMPLE_ROW = re.compile(r"^\| \d+ \| `([A-F]/[a-z0-9]+)` \|")
DIFF_ROW = re.compile(r"^\| `([A-F]/[a-z0-9]+)` \| (T\d+) \| `([^`]+)` \| `([^`]+)` \|")


def cohen_kappa(a: list[str], b: list[str]) -> float:
    """κ de Cohen nominal entre dos listas de categorías de igual largo."""
    if len(a) != len(b) or not a:
        raise ValueError("las listas deben tener el mismo largo, mayor que 0")
    n = len(a)
    po = sum(x == y for x, y in zip(a, b)) / n
    ca, cb = Counter(a), Counter(b)
    pe = sum(ca[k] * cb[k] for k in set(ca) | set(cb)) / (n * n)
    return 1.0 if pe == 1 else (po - pe) / (1 - pe)


def read_lines(path: str) -> list[str]:
    with open(path, encoding="utf-8") as f:
        return f.read().splitlines()


def sample_and_diffs(juez_md: str) -> tuple[list[str], dict[tuple[str, str], str]]:
    """Fichas de la muestra y puntajes del 2.º juez que difieren, leídos de segundo-juez.md."""
    sample: list[str] = []
    diffs: dict[tuple[str, str], str] = {}
    for line in read_lines(juez_md):
        if m := SAMPLE_ROW.match(line):
            sample.append(m.group(1))
        elif m := DIFF_ROW.match(line):
            diffs[(m.group(1), m.group(2))] = m.group(4)
    return sample, diffs


def first_scores(analysis: str, ficha: str) -> dict[str, str]:
    path = os.path.join(analysis, ficha + ".md")
    with open(path, encoding="utf-8") as f:
        fm = parse_front_matter(f.read(), path)
    return parse_mapping(fm["scores"], path)


def all_fichas(analysis: str) -> list[str]:
    """Las 60 fichas (cada herramienta en cada nivel A-F), en orden determinista."""
    labels = sorted(
        d
        for d in os.listdir(analysis)
        if len(d) == 1 and d.isalpha() and os.path.isdir(os.path.join(analysis, d))
    )
    fichas: list[str] = []
    for label in labels:
        d = os.path.join(analysis, label)
        tools = sorted(f[:-3] for f in os.listdir(d) if f.endswith(".md"))
        fichas.extend(f"{label}/{t}" for t in tools)
    return fichas


def report(a: list[str], b: list[str], tipo: str) -> None:
    """Imprime κ, acuerdo simple y distribución del primer juez."""
    agree = sum(x == y for x, y in zip(a, b))
    print(f"κ de Cohen ({tipo}): {cohen_kappa(a, b):.3f}")
    print(f"acuerdo simple: {agree}/{len(a)} = {100 * agree / len(a):.1f} %")
    print(f"distribución 1.er juez: {dict(sorted(Counter(a).items()))}")


def write_kit(analysis: str, sample: list[str], out: str) -> None:
    """Copia cada ficha sin los campos del juez y una planilla CSV en blanco."""
    os.makedirs(out, exist_ok=True)
    with open(os.path.join(out, "planilla.csv"), "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(["ficha", "objetivo", "puntaje"])
        for ficha in sample:
            for t in TARGETS:
                w.writerow([ficha, t, ""])
            text = "\n".join(read_lines(os.path.join(analysis, ficha + ".md")))
            text = re.sub(r"^(scores|misread|scorer):.*$", r"\1: <oculto>", text, flags=re.M)
            text = text.split("\n## Verificación posterior")[0]
            name = os.path.join(out, ficha.replace("/", "-") + ".md")
            with open(name, "w", encoding="utf-8", newline="\n") as g:
                g.write(text + "\n")


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description="κ de Cohen de la muestra del segundo juez.")
    ap.add_argument("--analysis", default="analysis")
    ap.add_argument("--csv", help="planilla del evaluador independiente")
    ap.add_argument("--kit", help="directorio donde generar el kit a ciegas")
    ap.add_argument(
        "--all",
        action="store_true",
        help="usar las 60 fichas en vez de la muestra de control de 10",
    )
    args = ap.parse_args(argv)

    if args.kit:
        if args.all:
            fichas = all_fichas(args.analysis)
        else:
            fichas, _ = sample_and_diffs(os.path.join(args.analysis, "segundo-juez.md"))
            if len(fichas) != 10:
                print(f"error: la muestra tiene {len(fichas)} fichas, no 10", file=sys.stderr)
                return 1
        write_kit(args.analysis, fichas, args.kit)
        print(f"kit a ciegas: {len(fichas)} fichas -> {args.kit}")
        return 0

    if args.csv:
        with open(args.csv, encoding="utf-8-sig", newline="") as f:
            rows = list(csv.DictReader(f))
        a = [first_scores(args.analysis, r["ficha"])[r["objetivo"]] for r in rows]
        b = [r["puntaje"].strip() for r in rows]
        report(a, b, "entre evaluadores")
        return 0

    sample, diffs = sample_and_diffs(os.path.join(args.analysis, "segundo-juez.md"))
    if len(sample) != 10:
        print(f"error: la muestra tiene {len(sample)} fichas, no 10", file=sys.stderr)
        return 1
    a = []
    b = []
    for ficha in sample:
        for t, v in first_scores(args.analysis, ficha).items():
            a.append(v)
            b.append(diffs.get((ficha, t), v))
    report(a, b, "intra-evaluador")
    return 0


if __name__ == "__main__":
    sys.exit(main())
