#!/usr/bin/env python3
"""Genera el visor HTML de resultados (#20, opción A): un único `build/viewer/index.html`
autónomo (CSS, JS, datos y capturas incrustados) que se abre sin servidor ni Internet.

Fuentes (nada se copia a mano):
  - `analysis/matrix.csv`: puntajes, misread y nivel de cada celda (C7).
  - `analysis/<etiqueta>/<herramienta>.md`: metadatos y cuerpo de cada ficha (C6).
  - `analysis/<etiqueta>/img/<herramienta>.png`: capturas, embebidas en base64.
  - `docs/CONTRATOS.md`: descripción de los objetivos T1–T12.
  - `report/0N-*.md`: pie de cada captura.

Falla (código 1) si la matriz y las fichas no coinciden. Salida determinista.

Uso:
    python3 tools/build_viewer.py [--out build/viewer/index.html]
"""
from __future__ import annotations

import argparse
import base64
import csv
import hashlib
import html
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from build_matrix import (  # noqa: E402
    TARGETS, TOOL_ORDER, C6Error, cell_percent, parse_front_matter, parse_list,
    parse_mapping,
)

TEMPLATE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "viewer_template.html")
DATA_PLACEHOLDER = "/*__DATA__*/null"
LEVEL_DISPLAY = {"L5p": "L5′"}
META_KEYS = ["tool_version", "config", "release", "binary_sha256", "order",
             "time_min", "analyst", "scorer"]
TARGET_ROW = re.compile(r"^\|\s*(T\d+)\s*\|(.+?)\|(.+?)\|(.+?)\|\s*$")
IMG_REF = re.compile(r"!\[([^\]]*)\]\((analysis/[^)\s]+)\)")
LABEL_LINE = re.compile(r"^(Afirmación|Evidencia):")


class ViewerError(Exception):
    """Inconsistencia entre la matriz, las fichas o las fuentes del visor."""


# --------------------------------------------------------------------------- #
# Markdown mínimo (solo la sintaxis que usan las fichas), siempre escapado
# --------------------------------------------------------------------------- #
def render_inline(text: str) -> str:
    """Escapa el texto y aplica `código` y **negrita** (que puede contener código)."""
    parts = text.replace("\x00", "").split("`")
    codes: list[str] = []
    buf: list[str] = []
    for i, part in enumerate(parts):
        if i % 2 == 1 and i < len(parts) - 1:
            codes.append(f"<code>{html.escape(part, quote=True)}</code>")
            buf.append(f"\x00{len(codes) - 1}\x00")   # marcador; el código no se toca
        else:
            prefix = "`" if i % 2 == 1 else ""       # backtick sin cerrar: literal
            buf.append(html.escape(prefix + part, quote=True))
    out = re.sub(r"\*\*(.+?)\*\*", r"<strong>\1</strong>", "".join(buf))
    return re.sub(r"\x00(\d+)\x00", lambda m: codes[int(m.group(1))], out)


def slug(text: str) -> str:
    """Identificador simple para anclas: minúsculas, alfanumérico y guiones."""
    s = re.sub(r"[^0-9a-z]+", "-", text.lower()).strip("-")
    return s or "seccion"


def render_markdown(body: str, prefix: str) -> str:
    """Convierte el cuerpo de una ficha a HTML seguro. Anclas: `<prefix>-<slug>`."""
    lines = body.replace("\r\n", "\n").replace("\r", "\n").split("\n")
    out: list[str] = []
    para: list[str] = []
    items: list[str] = []
    seen: set[str] = set()

    def flush() -> None:
        if para:
            out.append("<p>" + render_inline(" ".join(para)) + "</p>")
            para.clear()
        if items:
            out.append("<ul>" + "".join(f"<li>{render_inline(x)}</li>" for x in items) + "</ul>")
            items.clear()

    i = 0
    while i < len(lines):
        raw = lines[i]
        line = raw.strip()
        if line.startswith("```"):
            flush()
            code: list[str] = []
            i += 1
            while i < len(lines) and not lines[i].strip().startswith("```"):
                code.append(lines[i])
                i += 1
            out.append("<pre><code>" + html.escape("\n".join(code)) + "</code></pre>")
        elif line.startswith("#"):
            flush()
            level = min(len(line) - len(line.lstrip("#")) + 1, 6)
            title = line.lstrip("#").strip()
            anchor = f"{prefix}-{slug(title)}"
            while anchor in seen:
                anchor += "-x"
            seen.add(anchor)
            out.append(f'<h{level} id="{anchor}">{render_inline(title)}</h{level}>')
        elif not line:
            flush()
        elif line.startswith("- "):
            if para:
                flush()
            items.append(line[2:])
        elif items and raw.startswith(" "):
            items[-1] += " " + line          # continuación del ítem
        else:
            if items or (para and LABEL_LINE.match(line)):
                flush()
            para.append(line)
        i += 1
    flush()
    return "\n".join(out)


# --------------------------------------------------------------------------- #
# Carga de fuentes
# --------------------------------------------------------------------------- #
def read_text(path: str) -> str:
    with open(path, "r", encoding="utf-8") as fh:
        return fh.read()


def split_ficha(text: str, path: str) -> tuple[dict[str, str], str]:
    """Devuelve (front matter, cuerpo) de una ficha C6."""
    fm = parse_front_matter(text, path)
    lines = text.replace("\r\n", "\n").split("\n")
    end = next(i for i in range(1, len(lines)) if lines[i].strip() == "---")
    return fm, "\n".join(lines[end + 1:])


def load_matrix(path: str) -> dict[str, dict]:
    """Agrupa matrix.csv por ficha: {'B/ghidra': {level, label, tool, scores, misread}}."""
    cells: dict[str, dict] = {}
    with open(path, "r", encoding="utf-8", newline="") as fh:
        for row in csv.DictReader(fh):
            key = f"{row['label']}/{row['tool']}"
            cell = cells.setdefault(key, {
                "level": row["level"], "label": row["label"], "tool": row["tool"],
                "scores": {}, "misread": [],
            })
            cell["scores"][row["target"]] = row["score"]
            if row["misread"] == "true":
                cell["misread"].append(row["target"])
    return cells


def load_targets(contratos: str) -> list[dict[str, str]]:
    """Descripción de T1–T12 desde la tabla de docs/CONTRATOS.md."""
    found: dict[str, dict[str, str]] = {}
    for ln in read_text(contratos).splitlines():
        m = TARGET_ROW.match(ln)
        if m and m.group(1) in TARGETS and m.group(1) not in found:
            found[m.group(1)] = {"id": m.group(1), "desc": m.group(2).strip(),
                                 "aspect": m.group(3).strip(), "full": m.group(4).strip()}
    faltan = [t for t in TARGETS if t not in found]
    if faltan:
        raise ViewerError(f"{contratos}: faltan objetivos en la tabla: {', '.join(faltan)}")
    return [found[t] for t in TARGETS]


def load_captions(report_dir: str) -> dict[str, str]:
    """{ruta de imagen: texto alternativo} a partir de report/0N-*.md."""
    caps: dict[str, str] = {}
    for fn in sorted(os.listdir(report_dir)):
        if fn.endswith(".md"):
            for alt, path in IMG_REF.findall(read_text(os.path.join(report_dir, fn))):
                caps.setdefault(path, alt)
    return caps


def embed_image(path: str) -> str:
    with open(path, "rb") as fh:
        return "data:image/png;base64," + base64.b64encode(fh.read()).decode("ascii")


# --------------------------------------------------------------------------- #
# Construcción de los datos
# --------------------------------------------------------------------------- #
def check_consistency(key: str, cell: dict, fm: dict[str, str], path: str) -> None:
    """La ficha y matrix.csv deben decir lo mismo (puntajes, misread, etiqueta, tool)."""
    if fm.get("label") != cell["label"] or fm.get("tool") != cell["tool"]:
        raise ViewerError(f"{path}: label/tool no coinciden con matrix.csv ({key})")
    if parse_mapping(fm["scores"], path) != cell["scores"]:
        raise ViewerError(f"{path}: los puntajes difieren de matrix.csv ({key})")
    if sorted(parse_list(fm["misread"], path)) != sorted(cell["misread"]):
        raise ViewerError(f"{path}: misread difiere de matrix.csv ({key})")


def level_summary(fichas: dict[str, dict], level: str) -> dict[str, int]:
    """Evaluado / recuperado / perdido / mal interpretado, como en matrix.md."""
    ev = rec = mal = 0
    for f in fichas.values():
        if f["level"] != level:
            continue
        for t, v in f["scores"].items():
            if v == "na":
                continue
            ev += 1
            rec += int(v) >= 1
            mal += t in f["misread"]
    return {"evaluated": ev, "recovered": rec, "lost": ev - rec, "misread": mal}


def build_ficha(root: str, cell: dict, captions: dict[str, str]) -> dict:
    """Ficha validada contra la matriz, con cuerpo HTML y captura embebida."""
    label, tool = cell["label"], cell["tool"]
    path = os.path.join(root, "analysis", label, f"{tool}.md")
    if not os.path.isfile(path):
        raise ViewerError(f"matrix.csv cita {label}/{tool}, pero no existe {path}")
    fm, body = split_ficha(read_text(path), path)
    check_consistency(f"{label}/{tool}", cell, fm, path)
    img_rel = f"analysis/{label}/img/{tool}.png"
    img_path = os.path.join(root, *img_rel.split("/"))
    img = None
    if os.path.isfile(img_path):
        img = {"src": embed_image(img_path), "path": img_rel,
               "alt": captions.get(img_rel, f"{tool} sobre {label}")}
    return {
        **cell,
        "misread": sorted(cell["misread"], key=TARGETS.index),
        "meta": {k: fm.get(k, "") for k in META_KEYS},
        "pct": cell_percent(cell["scores"]),
        "html": render_markdown(body, f"{label}-{tool}"),
        "img": img,
    }


def build_data(root: str) -> dict:
    """Reúne todo lo que el visor muestra, validando la coherencia de las fuentes."""
    matrix_csv = os.path.join(root, "analysis", "matrix.csv")
    cells = load_matrix(matrix_csv)
    captions = load_captions(os.path.join(root, "report"))
    fichas = {key: build_ficha(root, cells[key], captions) for key in sorted(cells)}
    levels = sorted({f["level"] for f in fichas.values()})
    with open(matrix_csv, "rb") as fh:
        csv_sha = hashlib.sha256(fh.read()).hexdigest()
    return {
        "source": {"matrix_csv_sha256": csv_sha},
        "tools": [t for t in TOOL_ORDER if any(f["tool"] == t for f in fichas.values())],
        "levels": [{"id": lv, "name": LEVEL_DISPLAY.get(lv, lv),
                    "label": next(f["label"] for f in fichas.values() if f["level"] == lv),
                    "summary": level_summary(fichas, lv)} for lv in levels],
        "targets": load_targets(os.path.join(root, "docs", "CONTRATOS.md")),
        "fichas": fichas,
    }


def render_html(data: dict, template: str) -> str:
    """Inserta los datos (JSON a prueba de `</script>`) en la plantilla."""
    if template.count(DATA_PLACEHOLDER) != 1:
        raise ViewerError("la plantilla debe contener el marcador de datos una sola vez")
    payload = json.dumps(data, ensure_ascii=False, sort_keys=True, separators=(",", ":"))
    payload = payload.replace("<", "\\u003c").replace(">", "\\u003e").replace("&", "\\u0026")
    return template.replace(DATA_PLACEHOLDER, payload)


def build(root: str) -> str:
    return render_html(build_data(root), read_text(TEMPLATE))


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description="Genera el visor HTML autónomo de resultados.")
    ap.add_argument("--root", default=".", help="Raíz del repositorio (def: .)")
    ap.add_argument("--out", default=os.path.join("build", "viewer", "index.html"))
    args = ap.parse_args(argv)
    try:
        page = build(args.root)
    except (ViewerError, C6Error) as e:
        print(f"ERROR: {e}", file=sys.stderr)
        return 1
    except (OSError, KeyError, StopIteration) as e:
        print(f"ERROR E/S: {e!r}", file=sys.stderr)
        return 2
    os.makedirs(os.path.dirname(args.out) or ".", exist_ok=True)
    with open(args.out, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(page)
    print(f"OK: visor -> {args.out} ({len(page.encode('utf-8')) // 1024} KB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
