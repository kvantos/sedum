#!/usr/bin/env python3
"""Checks the translation files, the layout files, tools/gen_i18n.py and tools/gen_faces.py."""
import importlib.util
import re
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def tool(name):
    spec = importlib.util.spec_from_file_location(name, ROOT / f"tools/{name}.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


gen = tool("gen_i18n")
faces = tool("gen_faces")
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


HEAD = 'number = 0\nname = "A"\n'
TEXT = '[[text]]\ntext = "{time}"\nat = [0, 20]\n'
# What is wrong, the file, the line and a piece of the message
MISTAKES = [
    ("unknown element", HEAD + "[[txt]]\n", 3, 'unknown element "txt". Possible: text, row'),
    ("unknown property", HEAD + TEXT + "colour = 1\n", 6, 'unknown property "colour" of text. Possible: text, at'),
    ("unknown property of the face", "author = 1\n" + HEAD + TEXT, 1, 'unknown property "author"'),
    ("unknown value", HEAD + '[[text]]\ntext = "{tme}"\nat = [0, 20]\n', 4, "unknown value {tme}. Possible: time"),
    ("unknown font", HEAD + TEXT + 'font = "huge"\n', 6, 'font: unknown word "huge". Possible: small'),
    ("unknown condition", HEAD + TEXT + 'when = "night"\n', 6, 'unknown condition "night". Possible: clock'),
    ("unknown part", HEAD + '[[use]]\npart = "sun"\n', 3, 'there is no "sun". Possible: p'),
    ("condition against itself", HEAD + TEXT + 'when = ["info", "not info"]\n', 6, "never hold together"),
    ("missing property", HEAD + '[[text]]\ntext = "{time}"\n', 3, '"at" of text is missing'),
    ("missing name", "number = 0\n" + TEXT, 1, "name: is missing"),
    ("missing brace", HEAD + '[[text]]\ntext = "{time"\nat = [0, 20]\n', 4, "a brace is missing"),
    ("text where a number belongs", HEAD + '[[disc]]\nat = [50, 50]\nradius = "5"\n', 5, "must be a whole number"),
    ("number out of range", "number = 256\n" + 'name = "A"\n' + TEXT, 1, "must be between 0 and 255"),
    ("place outside", HEAD + '[[text]]\ntext = "{time}"\nat = [0, 200]\n', 5, "at: y must be between 0 and 199"),
    ("place without y", HEAD + '[[text]]\ntext = "{time}"\nat = 5\n', 5, "must be [x, y]"),
    ("circle over the edge", HEAD + "[[disc]]\nat = [5, 50]\nradius = 6\n", 3, "disc leaves the screen"),
    ("box over the edge", HEAD + "[[box]]\nat = [190, 50]\nwidth = 20\nheight = 9\n", 3, "box leaves the screen"),
    ("words that nobody can translate", HEAD + '[[text]]\ntext = "at {time}"\nat = [0, 20]\n', 4, "translated"),
    ("single brackets", HEAD + TEXT.replace("[[text]]", "[text]"), 3, "two brackets"),
    ("not TOML", HEAD + "[[text]]\ntext = {time}\n", 4, ""),
    ("no elements", HEAD, 1, "at least one element"),
]


class Faces(unittest.TestCase):
    def run_with(self, files, what="--tables"):
        with tempfile.TemporaryDirectory() as folder:
            (Path(folder) / "parts").mkdir()
            (Path(folder) / "parts/p.toml").write_text("[[moon]]\nat = [50, 50]\nradius = 9\n", encoding="utf-8")
            for name, text in files.items():
                (Path(folder) / name).write_text(text, encoding="utf-8")
            out = Path(folder) / "out.c"
            r = subprocess.run([sys.executable, ROOT / "tools/gen_faces.py", folder, what, out], capture_output=True,
                               text=True)
            self.assertEqual(out.exists(), r.returncode == 0)
            return r.returncode, out.read_text(encoding="utf-8") if out.exists() else r.stderr

    def test_mistakes_name_the_line(self):
        for what, text, line, message in MISTAKES:
            with self.subTest(what):
                code, output = self.run_with({"a.toml": text})
                self.assertEqual(code, 1)
                self.assertEqual(len(output.splitlines()), 1, output)
                self.assertIn(f"a.toml:{line}: ", output)
                self.assertIn(message, output)

    def test_all_mistakes_at_once(self):
        code, output = self.run_with({"a.toml": HEAD + "[[txt]]\n" + TEXT + "colour = 1\n", "b.toml": TEXT,
                                      "parts/q.toml": '[[use]]\npart = "p"\n'})
        self.assertEqual(code, 1)
        for place in ("a.toml:3: ", "a.toml:7: ", "b.toml:1: number", "b.toml:1: name", "parts/q.toml:1: a part cannot"):
            self.assertIn(place, output)

    def test_number_and_name_belong_to_one_face(self):
        code, output = self.run_with({"a.toml": HEAD + TEXT, "b.toml": HEAD + TEXT})
        self.assertEqual(code, 1)
        self.assertIn("b.toml:1: number: a.toml has the same", output)
        self.assertIn("b.toml:2: name: a.toml has the same", output)

    def test_number_0_must_exist(self):
        code, output = self.run_with({"a.toml": HEAD.replace("0", "1") + TEXT})
        self.assertEqual(code, 1)
        self.assertIn("no face has number 0", output)

    def test_order_follows_the_numbers(self):
        code, output = self.run_with({"b.toml": HEAD + TEXT, "a.toml": 'number = 7\nname = "Ж\\""\n' + TEXT}, "--names")
        self.assertEqual(code, 0, output)
        self.assertIn('{0, "A"},\n    {7, "\\320\\226\\042"}', output)

    def test_part_gets_the_condition_of_its_use(self):
        code, output = self.run_with({"a.toml": HEAD + '[[use]]\npart = "p"\nwhen = "not info"\n'})
        self.assertEqual(code, 0, output)
        self.assertRegex(output, r'"parts/p.toml:1", .kind = FACE_MOON, .when_not = FACE_INFO')

    def test_hidden_files_of_editors_are_left_out(self):
        self.assertEqual(self.run_with({"a.toml": HEAD + TEXT, ".#a.toml": "?"})[0], 0)


class FacesDocument(unittest.TestCase):
    text = (ROOT / "ui/faces/README.md").read_text(encoding="utf-8")

    def test_every_word_is_there(self):
        for name, properties in {**faces.ELEMENTS, "use": {"part": None}}.items():
            part = re.search(rf"^### {name}\n(.*?)(?=^### |\Z)", self.text, re.M | re.S)
            self.assertIsNotNone(part, name)
            for p in properties:
                self.assertRegex(part[1], rf"`{p}( = [^`]*)?`", f"{p} of {name}")
        for word in [*faces.FONTS, *faces.SYMBOLS, *faces.SHOWS, *faces.CONDITIONS, *(f"{{{v}}}" for v in faces.VALUES)]:
            self.assertIn(f"`{word}`", self.text)

    def test_starting_values_are_right(self):
        for name, properties in faces.ELEMENTS.items():
            part = re.search(rf"^### {name}\n(.*?)(?=^### |\Z)", self.text, re.M | re.S)[1]
            for p, value in re.findall(r"`(\w+) = ([^`]*)`", re.sub(r"```.*?```", "", part, flags=re.S)):
                start = properties[p][1]
                start = start[0] if isinstance(start, list) else start
                self.assertEqual(value, str(start).lower() if not isinstance(start, str) else f'"{start}"', f"{name} {p}")

    def test_examples_work(self):
        examples = re.findall(r"```toml\n(.*?)```", self.text, re.S)
        self.assertEqual(len(examples), len(faces.ELEMENTS) + 2)
        for e in examples:
            with tempfile.TemporaryDirectory() as folder:
                (Path(folder) / "parts").mkdir()
                (Path(folder) / "parts/moon.toml").write_text((ROOT / "ui/faces/parts/moon.toml").read_text())
                (Path(folder) / "a.toml").write_text(HEAD + TEXT, encoding="utf-8")
                head = "" if "number =" in e else 'number = 1\nname = "B"\n'
                (Path(folder) / "b.toml").write_text(head + e, encoding="utf-8")
                self.assertEqual(faces.load(Path(folder))[1], [], e)


if __name__ == "__main__":
    unittest.main()
