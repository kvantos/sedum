#!/usr/bin/env python3
"""Checks the translation files and tools/gen_i18n.py."""
import importlib.util
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location("gen_i18n", ROOT / "tools/gen_i18n.py")
gen = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gen)
LANGUAGES = [l for l in gen.LANGUAGES if l != "en"]


class Translations(unittest.TestCase):
    def test_every_text_is_translated(self):
        wanted = {k for k in gen.read_po(ROOT / "po/sedum.pot") if k[1]}
        self.assertGreater(len(wanted), 90)
        for l in LANGUAGES:
            done = {k for k, (text, fuzzy) in gen.read_po(ROOT / f"po/{l}.po").items() if text and not fuzzy and k[1]}
            self.assertEqual(wanted - done, set(), l)

    def test_every_file_says_who_checked_it(self):
        for l in LANGUAGES:
            self.assertIn("X-Checked-By: ", gen.read_po(ROOT / f"po/{l}.po")[None, ""][0], l)

    def run_with(self, entry):
        with tempfile.TemporaryDirectory() as folder:
            for l in LANGUAGES:
                (Path(folder) / f"{l}.po").write_text('msgid ""\nmsgstr "x"\n\n' + entry, encoding="utf-8")
            out = Path(folder) / "out.c"
            r = subprocess.run([sys.executable, ROOT / "tools/gen_i18n.py", folder, out], capture_output=True, text=True)
            return r.returncode, out.read_text(encoding="utf-8") if out.exists() else r.stderr

    def test_uncertain_and_empty_entries_are_left_out(self):
        self.assertNotIn("Nope", self.run_with('#, fuzzy\nmsgid "A"\nmsgstr "Nope"\n')[1])
        self.assertNotIn('"A"', self.run_with('msgid "A"\nmsgstr ""\n')[1])
        self.assertIn('{"A", "Ж\\042\\134"}', self.run_with('msgid "A"\nmsgstr ""\n"Ж\\"\\\\"\n')[1])

    def test_wrong_percent_sign_stops_the_build(self):
        self.assertEqual(self.run_with('msgid "%d min"\nmsgstr "%d мин"\n')[0], 0)
        for bad in ("%s мин", "мин", "%d %d", "100% %d"):
            self.assertNotEqual(self.run_with(f'msgid "%d min"\nmsgstr "{bad}"\n')[0], 0, bad)
        self.assertNotEqual(self.run_with('msgid "A"\nmsgstr "%s"\n')[0], 0)


if __name__ == "__main__":
    unittest.main()
