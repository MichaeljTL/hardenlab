#!/usr/bin/env python3
"""Genera la matriz C7 (`analysis/matrix.csv` y `analysis/matrix.md`) a partir de las
fichas C6 (`analysis/<etiqueta>/<herramienta>.md`), una vez que el juez puso los puntajes.

Solo usa la biblioteca estándar y no accede a la red. Valida cada ficha contra el
contrato C6 y falla con código distinto de 0 ante cualquier incumplimiento.

Uso:
    python3 tools/build_matrix.py --sums SHA256SUMS --niveles A=L2,B=L0,C=L3,D=L1,E=L5,F=L4
"""
import argparse
import os
import sys

# Herramientas válidas (C6) y su orden canónico para la salida determinista.
TOOL_ORDER = [
    "file", "readelf", "objdump", "strings", "binwalk",
    "ghidra", "radare2", "gdb", "strace", "ltrace",
]
TOOLS = set(TOOL_ORDER)
TARGETS = [f"T{i}" for i in range(1, 13)]        # T1..T12
TARGET_SET = set(TARGETS)
VALID_SCORES = {"0", "1", "2", "na"}
REQUIRED_KEYS = [
    "label", "tool", "tool_version", "config", "analyst",
    "release", "binary_sha256", "order", "time_min",
    "scores", "misread", "scorer",
]
CSV_HEADER = [
    "level", "label", "tool", "tool_version", "target",
    "score", "misread", "release", "analyst", "scorer", "evidence",
]


class C6Error(Exception):
    """Incumplimiento del contrato C6 en una ficha."""


# --------------------------------------------------------------------------- #
# Parseo del front matter (subconjunto simple de YAML, LF o CRLF)
# --------------------------------------------------------------------------- #
def _strip_inline_comment(val):
    """Quita un comentario ' #...' final, respetando {} y []."""
    depth = 0
    for i, c in enumerate(val):
        if c in "{[":
            depth += 1
        elif c in "}]":
            depth -= 1
        elif c == "#" and depth == 0 and (i == 0 or val[i - 1] in " \t"):
            return val[:i].rstrip()
    return val.rstrip()


def parse_front_matter(text, path):
    """Devuelve un dict clave->valor (str) del front matter. Exige apertura y cierre."""
    lines = text.replace("\r\n", "\n").replace("\r", "\n").split("\n")
    if not lines or lines[0].strip() != "---":
        raise C6Error(f"{path}: el documento no empieza con '---'")
    closed = False
    body = []
    for ln in lines[1:]:
        if ln.strip() == "---":
            closed = True
            break
        body.append(ln)
    if not closed:
        raise C6Error(f"{path}: front matter sin cerrar (falta '---')")
    data = {}
    for ln in body:
        stripped = ln.strip()
        if not stripped or stripped.startswith("#"):
            continue
        if ":" not in ln:
            continue
        key, _, val = ln.partition(":")
        data[key.strip()] = _strip_inline_comment(val.strip())
    return data


def parse_mapping(raw, path):
    """Parsea `{T1: 2, T2: na, ...}` a dict; detecta duplicados."""
    s = raw.strip()
    if not (s.startswith("{") and s.endswith("}")):
        raise C6Error(f"{path}: 'scores' debe tener la forma {{T1: v, ...}}")
    inner = s[1:-1].strip()
    out = {}
    if not inner:
        return out
    for pair in inner.split(","):
        if ":" not in pair:
            raise C6Error(f"{path}: par inválido en 'scores': {pair!r}")
        k, _, v = pair.partition(":")
        k, v = k.strip(), v.strip()
        if k in out:
            raise C6Error(f"{path}: objetivo duplicado en 'scores': {k}")
        out[k] = v
    return out


def parse_list(raw, path):
    """Parsea `[T6, T8]` o `[]` a lista."""
    s = raw.strip()
    if not (s.startswith("[") and s.endswith("]")):
        raise C6Error(f"{path}: 'misread' debe tener la forma [..]")
    inner = s[1:-1].strip()
    return [x.strip() for x in inner.split(",") if x.strip()] if inner else []


# --------------------------------------------------------------------------- #
# Validación de una ficha C6
# --------------------------------------------------------------------------- #
def validate_ficha(fm, path, sums):
    """Valida el front matter contra C6 y devuelve un registro normalizado."""
    faltan = [k for k in REQUIRED_KEYS if k not in fm]
    if faltan:
        raise C6Error(f"{path}: campos faltantes: {', '.join(faltan)}")

    tool = fm["tool"]
    if tool not in TOOLS:
        raise C6Error(f"{path}: tool desconocido: {tool!r}")

    scores = parse_mapping(fm["scores"], path)
    for k in scores:
        if k not in TARGET_SET:
            raise C6Error(f"{path}: objetivo fuera de rango T1–T12: {k}")
    faltan_t = [t for t in TARGETS if t not in scores]
    if faltan_t:
        raise C6Error(f"{path}: objetivo faltante en 'scores': {', '.join(faltan_t)}")
    for t, v in scores.items():
        if v not in VALID_SCORES:
            raise C6Error(f"{path}: puntaje fuera de {{0,1,2,na}} en {t}: {v!r}")

    misread = parse_list(fm["misread"], path)
    for t in misread:
        if t not in TARGET_SET:
            raise C6Error(f"{path}: objetivo inválido en 'misread': {t}")

    label = fm["label"]
    sha = fm["binary_sha256"].strip().lower()
    esperado = sums.get(f"secvault-{label}")
    if esperado is None:
        raise C6Error(f"{path}: no hay sha para 'secvault-{label}' en --sums")
    if sha != esperado:
        raise C6Error(f"{path}: binary_sha256 no coincide con --sums para {label}")

    return {
        "label": label,
        "tool": tool,
        "tool_version": fm["tool_version"],
        "release": fm["release"],
        "analyst": fm["analyst"],
        "scorer": fm["scorer"],
        "scores": scores,
        "misread": set(misread),
    }


# --------------------------------------------------------------------------- #
# Carga de entradas
# --------------------------------------------------------------------------- #
def load_sums(path):
    """Lee SHA256SUMS -> {nombre_archivo: sha_minuscula}."""
    out = {}
    with open(path, "r", encoding="utf-8", errors="replace") as fh:
        for ln in fh:
            ln = ln.strip()
            if not ln:
                continue
            parts = ln.split()
            if len(parts) < 2:
                continue
            sha = parts[0].lower()
            name = parts[-1].lstrip("*")        # '*' = modo binario de sha256sum
            name = os.path.basename(name)
            out[name] = sha
    return out


def parse_niveles(raw):
    """Parsea 'A=L2,B=L0' -> {'A':'L2','B':'L0'}."""
    out = {}
    for item in raw.split(","):
        item = item.strip()
        if not item:
            continue
        if "=" not in item:
            raise C6Error(f"--niveles: entrada inválida: {item!r}")
        label, _, level = item.partition("=")
        out[label.strip()] = level.strip()
    return out


def iter_fichas(analysis_dir):
    """Devuelve (label, tool, ruta) de cada ficha, en orden determinista."""
    found = []
    for label in sorted(os.listdir(analysis_dir)):
        d = os.path.join(analysis_dir, label)
        if not os.path.isdir(d) or len(label) != 1:
            continue
        for fn in sorted(os.listdir(d)):
            if not fn.endswith(".md"):
                continue
            tool = fn[:-3]
            if tool in TOOLS:
                found.append((label, tool, os.path.join(d, fn)))
    return found


# --------------------------------------------------------------------------- #
# Construcción de la salida
# --------------------------------------------------------------------------- #
def build_rows(records, niveles):
    """Lista de filas CSV (dicts), ordenadas de forma determinista."""
    def tool_rank(rec):
        return TOOL_ORDER.index(rec["tool"])

    rows = []
    for rec in sorted(records, key=lambda r: (r["label"], tool_rank(r))):
        label = rec["label"]
        level = niveles.get(label, "")
        for i, t in enumerate(TARGETS, start=1):
            rows.append({
                "level": level,
                "label": label,
                "tool": rec["tool"],
                "tool_version": rec["tool_version"],
                "target": t,
                "score": rec["scores"][t],
                "misread": "true" if t in rec["misread"] else "false",
                "release": rec["release"],
                "analyst": rec["analyst"],
                "scorer": rec["scorer"],
                "evidence": f"analysis/{label}/{rec['tool']}.md#t{i}",
            })
    return rows


def render_csv(rows):
    """Serializa las filas a CSV determinista (sin depender de dialecto regional)."""
    buf = [",".join(CSV_HEADER)]
    for r in rows:
        buf.append(",".join(str(r[c]) for c in CSV_HEADER))
    return "\n".join(buf) + "\n"


def cell_percent(scores):
    """Porcentaje sobre el máximo (2 por objetivo), sin contar 'na'. None si todo na."""
    num = den = 0
    for v in scores.values():
        if v == "na":
            continue
        num += int(v)
        den += 2
    if den == 0:
        return None
    return round(100 * num / den)


def render_md(records, niveles):
    """Tabla herramientas × niveles con el porcentaje obtenido."""
    # columnas: niveles presentes, ordenados por nombre de nivel
    labels_by_level = {}
    for label, level in niveles.items():
        labels_by_level.setdefault(level, label)
    levels = sorted(labels_by_level)
    # índice (tool, label) -> record
    by_tl = {(r["tool"], r["label"]): r for r in records}

    out = ["# Matriz de recuperación (C7)", ""]
    out.append("Generada por `tools/build_matrix.py`. No editar a mano. "
               "Porcentaje sobre el máximo posible (2 por objetivo), sin contar `na`.")
    out.append("")
    header = ["herramienta"] + [f"{lv} ({labels_by_level[lv]})" for lv in levels]
    out.append("| " + " | ".join(header) + " |")
    out.append("|" + "|".join(["---"] * len(header)) + "|")
    for tool in TOOL_ORDER:
        if not any((tool, labels_by_level[lv]) in by_tl for lv in levels):
            continue
        cells = [tool]
        for lv in levels:
            rec = by_tl.get((tool, labels_by_level[lv]))
            if rec is None:
                cells.append("·")
                continue
            pct = cell_percent(rec["scores"])
            cells.append("—" if pct is None else f"{pct}%")
        out.append("| " + " | ".join(cells) + " |")
    return "\n".join(out) + "\n"


# --------------------------------------------------------------------------- #
# main
# --------------------------------------------------------------------------- #
def run(analysis_dir, sums_path, niveles_raw):
    """Devuelve (csv_text, md_text, records). Lanza C6Error ante incumplimientos."""
    sums = load_sums(sums_path)
    niveles = parse_niveles(niveles_raw)
    records = []
    for label, tool, path in iter_fichas(analysis_dir):
        with open(path, "r", encoding="utf-8", errors="replace") as fh:
            text = fh.read()
        fm = parse_front_matter(text, path)
        if fm.get("tool", tool) != tool:
            raise C6Error(
                f"{path}: 'tool' ({fm.get('tool')}) no coincide con el nombre de archivo ({tool})")
        if fm.get("label", label) != label:
            raise C6Error(
                f"{path}: 'label' ({fm.get('label')}) no coincide con el directorio ({label})")
        records.append(validate_ficha(fm, path, sums))
    return (render_csv(build_rows(records, niveles)),
            render_md(records, niveles),
            records)


def main(argv=None):
    ap = argparse.ArgumentParser(description="Genera la matriz C7 a partir de las fichas C6.")
    ap.add_argument("--sums", required=True, help="SHA256SUMS descargado de la Release")
    ap.add_argument("--niveles", required=True, help="Mapeo etiqueta=nivel, p. ej. A=L2,B=L0,...")
    ap.add_argument("--analysis", default="analysis", help="Directorio de fichas (por defecto analysis/)")
    ap.add_argument("--out-csv", default=None, help="Ruta de salida CSV (def: <analysis>/matrix.csv)")
    ap.add_argument("--out-md", default=None, help="Ruta de salida MD (def: <analysis>/matrix.md)")
    args = ap.parse_args(argv)

    out_csv = args.out_csv or os.path.join(args.analysis, "matrix.csv")
    out_md = args.out_md or os.path.join(args.analysis, "matrix.md")
    try:
        csv_text, md_text, records = run(args.analysis, args.sums, args.niveles)
    except C6Error as e:
        print(f"ERROR C6: {e}", file=sys.stderr)
        return 1
    except OSError as e:
        print(f"ERROR E/S: {e}", file=sys.stderr)
        return 2
    if not records:
        print("ERROR: no se encontraron fichas C6 en el directorio de análisis", file=sys.stderr)
        return 3
    with open(out_csv, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(csv_text)
    with open(out_md, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(md_text)
    print(f"OK: {len(records)} fichas -> {out_csv} y {out_md}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
