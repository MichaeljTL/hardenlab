#!/usr/bin/env python3
"""Tests de `build_matrix.py` (C7). Solo `unittest` y stdlib.

Las fichas de ejemplo C6 van embebidas en este archivo (una por caso), según pide #18.
Ejecutar: python3 -m unittest tools/test_build_matrix.py
"""
import contextlib
import io
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build_matrix as bm  # noqa: E402

SHA_A = "a" * 64
SHA_B = "b" * 64


def ficha(**over):
    """Construye el texto de una ficha C6 válida, con sustituciones puntuales."""
    f = {
        "label": "A",
        "tool": "file",
        "tool_version": "5.47",
        "config": "default",
        "analyst": "ana",
        "release": "bin-v1",
        "binary_sha256": SHA_A,
        "order": "1",
        "time_min": "5",
        "scores": "{T1: 2, T2: 1, T3: 0, T4: na, T5: 1, T6: 0, "
                  "T7: 1, T8: 0, T9: na, T10: na, T11: 1, T12: 2}",
        "misread": "[T6]",
        "scorer": "juez",
    }
    f.update(over)
    fm = "\n".join(f"{k}: {v}" for k, v in f.items())
    return f"---\n{fm}\n---\n\n## T1\nAfirmación: x\nEvidencia: y\n"


def write_tree(tmp, fichas, sums=None):
    """Crea analysis/<label>/<tool>.md y un SHA256SUMS. Devuelve (analysis_dir, sums_path)."""
    analysis = os.path.join(tmp, "analysis")
    for label, tool, text in fichas:
        d = os.path.join(analysis, label)
        os.makedirs(d, exist_ok=True)
        with open(os.path.join(d, f"{tool}.md"), "w", encoding="utf-8", newline="") as fh:
            fh.write(text)
    sums = sums if sums is not None else {"secvault-A": SHA_A, "secvault-B": SHA_B}
    sums_path = os.path.join(tmp, "SHA256SUMS")
    with open(sums_path, "w", encoding="utf-8") as fh:
        for name, sha in sums.items():
            fh.write(f"{sha}  {name}\n")
    return analysis, sums_path


class TestValido(unittest.TestCase):
    def test_ficha_valida_genera_12_filas(self):
        with tempfile.TemporaryDirectory() as tmp:
            analysis, sums = write_tree(tmp, [("A", "file", ficha())])
            csv_text, md_text, recs = bm.run(analysis, sums, "A=L1")
            self.assertEqual(len(recs), 1)
            filas = csv_text.strip().split("\n")
            self.assertEqual(filas[0], ",".join(bm.CSV_HEADER))
            self.assertEqual(len(filas) - 1, 12)        # 12 objetivos
            # primera fila de datos
            self.assertTrue(filas[1].startswith("L1,A,file,5.47,T1,2,false,bin-v1,ana,juez,"))
            self.assertIn("analysis/A/file.md#t1", filas[1])
            # T6 marcado como misread
            t6 = [f for f in filas if ",T6," in f][0]
            self.assertIn(",T6,0,true,", t6)
            self.assertIn("# Matriz de recuperación (C7)", md_text)

    def test_porcentaje_md(self):
        # scores: 2,1,0,na,1,0,1,0,na,na,1,2 -> suma=8, objetivos no-na=9, max=18 -> 44%
        with tempfile.TemporaryDirectory() as tmp:
            analysis, sums = write_tree(tmp, [("A", "file", ficha())])
            _, md_text, _ = bm.run(analysis, sums, "A=L1")
            self.assertIn("44%", md_text)

    def test_tabla_por_nivel(self):
        # scores: 2,1,0,na,1,0,1,0,na,na,1,2 -> evaluado=9, recuperado=6 (>=1), perdido=3
        with tempfile.TemporaryDirectory() as tmp:
            analysis, sums = write_tree(tmp, [("A", "file", ficha())])
            _, md_text, _ = bm.run(analysis, sums, "A=L1")
            self.assertIn("Recuperado / perdido / mal interpretado por nivel", md_text)
            # misread=[T6] en la ficha de ejemplo -> mal interpretado = 1
            self.assertIn("| L1 | A | 9 | 6 | 3 | 1 |", md_text)

    def test_todo_na_muestra_guion(self):
        na = "{%s}" % ", ".join(f"{t}: na" for t in bm.TARGETS)
        with tempfile.TemporaryDirectory() as tmp:
            analysis, sums = write_tree(tmp, [("A", "file", ficha(scores=na))])
            _, md_text, _ = bm.run(analysis, sums, "A=L1")
            self.assertIn("—", md_text)

    def test_md_desconocido_se_ignora_con_aviso(self):
        with tempfile.TemporaryDirectory() as tmp:
            # 'notas.md' no es una herramienta: se ignora (con aviso), 'file.md' sí cuenta
            analysis, sums = write_tree(
                tmp, [("A", "file", ficha()), ("A", "notas", "texto suelto\n")]
            )
            err = io.StringIO()
            with contextlib.redirect_stderr(err):
                _, _, recs = bm.run(analysis, sums, "A=L1")
            self.assertEqual(len(recs), 1)
            self.assertIn("ADVERTENCIA", err.getvalue())
            self.assertIn("notas.md", err.getvalue())


class TestDeterminismo(unittest.TestCase):
    def test_dos_corridas_identicas(self):
        with tempfile.TemporaryDirectory() as tmp:
            analysis, sums = write_tree(
                tmp,
                [("A", "file", ficha()),
                 ("B", "radare2", ficha(label="B", tool="radare2", binary_sha256=SHA_B))],
            )
            a = bm.run(analysis, sums, "A=L1,B=L0")
            b = bm.run(analysis, sums, "A=L1,B=L0")
            self.assertEqual(a[0], b[0])
            self.assertEqual(a[1], b[1])

    def test_crlf_equivale_a_lf(self):
        with tempfile.TemporaryDirectory() as tmp:
            analysis, sums = write_tree(tmp, [("A", "file", ficha())])
            lf = bm.run(analysis, sums, "A=L1")[0]
        with tempfile.TemporaryDirectory() as tmp:
            crlf_text = ficha().replace("\n", "\r\n")
            analysis, sums = write_tree(tmp, [("A", "file", crlf_text)])
            crlf = bm.run(analysis, sums, "A=L1")[0]
        self.assertEqual(lf, crlf)


class TestValidacionFalla(unittest.TestCase):
    def _run_err(self, text, **kw):
        with tempfile.TemporaryDirectory() as tmp:
            label = kw.get("label", "A")
            tool = kw.get("tool", "file")
            analysis, sums = write_tree(tmp, [(label, tool, text)], sums=kw.get("sums"))
            with self.assertRaises(bm.C6Error):
                bm.run(analysis, sums, "A=L1,B=L0")

    def test_campo_faltante(self):
        t = ficha()
        t = t.replace("scorer: juez\n", "")           # quita 'scorer'
        self._run_err(t)

    def test_tool_desconocido(self):
        # archivo file.md pero tool: cheat -> validación directa
        fm = bm.parse_front_matter(ficha(tool="cheat"), "x")
        with self.assertRaises(bm.C6Error):
            bm.validate_ficha(fm, "x", {"secvault-A": SHA_A})

    def test_objetivo_faltante(self):
        sc = "{T1: 2, T2: 1, T3: 0, T4: na, T5: 1, T6: 0, T7: 1, T8: 0, T9: na, T10: na, T11: 1}"
        self._run_err(ficha(scores=sc))               # falta T12

    def test_objetivo_duplicado(self):
        sc = ("{T1: 2, T1: 1, T2: 1, T3: 0, T4: na, T5: 1, T6: 0, "
              "T7: 1, T8: 0, T9: na, T10: na, T11: 1, T12: 2}")
        self._run_err(ficha(scores=sc))

    def test_objetivo_t13(self):
        sc = ("{T1: 2, T2: 1, T3: 0, T4: na, T5: 1, T6: 0, T7: 1, T8: 0, "
              "T9: na, T10: na, T11: 1, T12: 2, T13: 1}")
        self._run_err(ficha(scores=sc))

    def test_puntaje_invalido(self):
        sc = ("{T1: 3, T2: 1, T3: 0, T4: na, T5: 1, T6: 0, "
              "T7: 1, T8: 0, T9: na, T10: na, T11: 1, T12: 2}")
        self._run_err(ficha(scores=sc))

    def test_sha_no_coincide(self):
        self._run_err(ficha(binary_sha256="c" * 64))

    def test_label_no_en_niveles(self):
        # ficha con etiqueta A pero --niveles no la incluye -> debe fallar
        with tempfile.TemporaryDirectory() as tmp:
            analysis, sums = write_tree(tmp, [("A", "file", ficha())])
            with self.assertRaises(bm.C6Error):
                bm.run(analysis, sums, "B=L0")

    def test_front_matter_sin_cerrar(self):
        texto = "---\nlabel: A\ntool: file\n\n## T1\nsin cierre\n"
        with self.assertRaises(bm.C6Error):
            bm.parse_front_matter(texto, "x")


class TestMainCodigoSalida(unittest.TestCase):
    def test_main_ok(self):
        with tempfile.TemporaryDirectory() as tmp:
            analysis, sums = write_tree(tmp, [("A", "file", ficha())])
            rc = bm.main(["--sums", sums, "--niveles", "A=L1", "--analysis", analysis])
            self.assertEqual(rc, 0)
            self.assertTrue(os.path.exists(os.path.join(analysis, "matrix.csv")))
            self.assertTrue(os.path.exists(os.path.join(analysis, "matrix.md")))

    def test_main_falla_sha(self):
        with tempfile.TemporaryDirectory() as tmp:
            analysis, sums = write_tree(tmp, [("A", "file", ficha(binary_sha256="d" * 64))])
            rc = bm.main(["--sums", sums, "--niveles", "A=L1", "--analysis", analysis])
            self.assertNotEqual(rc, 0)

    def test_main_sin_fichas(self):
        with tempfile.TemporaryDirectory() as tmp:
            analysis = os.path.join(tmp, "analysis")
            os.makedirs(analysis)
            sums = os.path.join(tmp, "SHA256SUMS")
            open(sums, "w").close()
            rc = bm.main(["--sums", sums, "--niveles", "A=L1", "--analysis", analysis])
            self.assertNotEqual(rc, 0)


if __name__ == "__main__":
    unittest.main()
