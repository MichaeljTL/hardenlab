"""Pruebas del visor HTML (#20). Uso: python3 -m unittest tools/test_build_viewer.py

Comprueban, sobre los datos reales del repositorio, que el visor dice lo mismo que
analysis/matrix.csv, analysis/matrix.md y las fichas C6, y que es autónomo y seguro.
"""
import base64
import csv
import json
import os
import re
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
from build_matrix import parse_front_matter, parse_list  # noqa: E402
from build_viewer import (  # noqa: E402
    DATA_PLACEHOLDER, ViewerError, build, build_data, check_consistency, render_html,
    render_markdown,
)

DATA_RE = re.compile(r'<script type="application/json" id="data">(.*?)</script>', re.S)


def read(path: str) -> str:
    with open(os.path.join(ROOT, path), encoding="utf-8") as fh:
        return fh.read()


class VisorDatosTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.page = build(ROOT)
        cls.data = json.loads(DATA_RE.search(cls.page).group(1))

    def test_generacion_determinista(self) -> None:
        self.assertEqual(self.page, build(ROOT))

    def test_porcentajes_iguales_a_matrix_md(self) -> None:
        md = read("analysis/matrix.md").splitlines()
        head = next(ln for ln in md if ln.startswith("| herramienta"))
        labels = re.findall(r"\((\w)\)", head)
        filas = [ln for ln in md if ln.startswith("| ") and not ln.startswith("| herramienta")
                 and not ln.startswith("| nivel") and ln.count("|") == len(labels) + 2]
        self.assertEqual(len(filas), 10)
        for ln in filas:
            celdas = [c.strip() for c in ln.strip("|").split("|")]
            tool, pcts = celdas[0], celdas[1:]
            for label, pct in zip(labels, pcts):
                f = self.data["fichas"][f"{label}/{tool}"]
                self.assertEqual("—" if f["pct"] is None else f"{f['pct']}%", pct, f"{label}/{tool}")

    def test_resumen_por_nivel_igual_a_matrix_md(self) -> None:
        filas = {m.group(1): tuple(int(x) for x in m.groups()[2:]) for m in re.finditer(
            r"^\| (L\w+) \| (\w) \| (\d+) \| (\d+) \| (\d+) \| (\d+) \|$",
            read("analysis/matrix.md"), re.M)}
        self.assertEqual(len(filas), 6)
        for lv in self.data["levels"]:
            s = lv["summary"]
            self.assertEqual(filas[lv["id"]],
                             (s["evaluated"], s["recovered"], s["lost"], s["misread"]), lv["id"])

    def test_cada_fila_de_matrix_csv_presente(self) -> None:
        with open(os.path.join(ROOT, "analysis", "matrix.csv"), encoding="utf-8") as fh:
            filas = list(csv.DictReader(fh))
        self.assertEqual(len(filas), 720)
        for r in filas:
            f = self.data["fichas"][f"{r['label']}/{r['tool']}"]
            self.assertEqual(f["level"], r["level"])
            self.assertEqual(f["scores"][r["target"]], r["score"])
            self.assertEqual(r["target"] in f["misread"], r["misread"] == "true")

    def test_sha_y_misread_iguales_a_las_fichas(self) -> None:
        self.assertEqual(len(self.data["fichas"]), 60)
        for key, f in self.data["fichas"].items():
            fm = parse_front_matter(read(f"analysis/{key}.md"), key)
            self.assertEqual(f["meta"]["binary_sha256"], fm["binary_sha256"], key)
            self.assertEqual(f["misread"], parse_list(fm["misread"], key), key)

    def test_misread_de_binwalk_visible(self) -> None:
        for label in "CDE":
            self.assertEqual(self.data["fichas"][f"{label}/binwalk"]["misread"], ["T12"])

    def test_imagenes_embebidas_existen(self) -> None:
        en_disco = sorted(f"analysis/{lb}/img/{fn}" for lb in "ABCDEF"
                          if os.path.isdir(os.path.join(ROOT, "analysis", lb, "img"))
                          for fn in os.listdir(os.path.join(ROOT, "analysis", lb, "img")))
        embebidas = sorted(f["img"]["path"] for f in self.data["fichas"].values() if f["img"])
        self.assertEqual(embebidas, en_disco)
        self.assertEqual(len(embebidas), 10)
        for f in self.data["fichas"].values():
            if f["img"]:
                raw = base64.b64decode(f["img"]["src"].split(",", 1)[1])
                self.assertTrue(raw.startswith(b"\x89PNG"), f["img"]["path"])
                self.assertTrue(f["img"]["alt"])

    def test_sin_recursos_externos(self) -> None:
        self.assertIsNone(re.search(r"""(src|href)\s*=\s*["']?\s*(https?:)?//""", self.page, re.I))
        self.assertIsNone(re.search(r"url\(\s*['\"]?\s*(https?:)?//", self.page, re.I))
        self.assertNotIn("@import", self.page)
        self.assertNotIn("<link", self.page)
        self.assertIsNone(re.search(r"<script[^>]+src=", self.page))
        self.assertIsNone(re.search(r"\b(fetch|XMLHttpRequest|import\()", self.page))

    def test_anclas_internas_validas(self) -> None:
        targets = {t["id"] for t in self.data["targets"]}
        levels = {lv["id"] for lv in self.data["levels"]}
        for href in re.findall(r'href="#([^"]*)"', self.page):
            parts = href.split("/")
            if parts[0] == "objetivo":
                self.assertIn(parts[1], targets)
            elif parts[0] == "nivel":
                self.assertIn(parts[1], levels)
            else:
                self.assertEqual(href, "matriz")
        for key, f in self.data["fichas"].items():
            ids = re.findall(r'id="([^"]+)"', f["html"])
            self.assertEqual(len(ids), len(set(ids)), key)
            prefijo = key.replace("/", "-")
            for t in self.data["fichas"][key]["scores"]:   # destino de #ficha/X/tool/Tk
                self.assertIn(f"{prefijo}-{t.lower()}", ids, key)

    def test_objetivos_t1_t12_completos(self) -> None:
        self.assertEqual([t["id"] for t in self.data["targets"]], [f"T{i}" for i in range(1, 13)])
        self.assertTrue(all(t["desc"] and t["full"] for t in self.data["targets"]))


class VisorSeguridadTest(unittest.TestCase):
    def test_markdown_escapa_html(self) -> None:
        out = render_markdown('<script>alert(1)</script> `<b>` **x<y**', "p")
        self.assertNotIn("<script>", out)
        self.assertIn("&lt;script&gt;", out)
        self.assertIn("<code>&lt;b&gt;</code>", out)
        self.assertIn("<strong>x&lt;y</strong>", out)
        self.assertEqual(render_markdown("**lee `/proc/**x`**", "p"),
                         "<p><strong>lee <code>/proc/**x</code></strong></p>")

    def test_markdown_bloques(self) -> None:
        out = render_markdown("## T1\nAfirmación: a\nEvidencia: b\n- uno\n  sigue\n```c\nint *p;\n```", "B-gdb")
        self.assertIn('<h3 id="B-gdb-t1">T1</h3>', out)
        self.assertIn("<p>Afirmación: a</p>\n<p>Evidencia: b</p>", out)
        self.assertIn("<li>uno sigue</li>", out)
        self.assertIn("<pre><code>int *p;</code></pre>", out)
        self.assertEqual(render_markdown("a **b\nc** d", "p"), "<p>a <strong>b c</strong> d</p>")

    def test_json_no_cierra_el_script(self) -> None:
        page = render_html({"x": "</script><script>alert(1)</script>"},
                           f"<script>{DATA_PLACEHOLDER}</script>")
        self.assertEqual(page.count("</script>"), 1)
        self.assertEqual(json.loads(page[8:-9]), {"x": "</script><script>alert(1)</script>"})

    def test_incoherencia_ficha_matriz_falla(self) -> None:
        cell = {"label": "B", "tool": "gdb", "scores": {"T1": "2"}, "misread": []}
        with self.assertRaises(ViewerError):
            check_consistency("B/gdb", cell, {"label": "B", "tool": "gdb",
                                              "scores": "{T1: 1}", "misread": "[]"}, "x")
        with self.assertRaises(ViewerError):
            check_consistency("B/gdb", cell, {"label": "B", "tool": "gdb",
                                              "scores": "{T1: 2}", "misread": "[T1]"}, "x")

    def test_build_data_usa_las_60_fichas(self) -> None:
        self.assertEqual(len(build_data(ROOT)["fichas"]), 60)


if __name__ == "__main__":
    unittest.main()
