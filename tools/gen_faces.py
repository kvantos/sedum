#!/usr/bin/env python3
"""Turns the layout files of Main into C.

    gen_faces.py FOLDER --tables FILE   elements of all faces, for ui/
    gen_faces.py FOLDER --names FILE    numbers and names, for the settings in core/
    gen_faces.py FOLDER --texts FILE    names for xgettext, see update_po.sh

FOLDER is ui/faces. Its README.md explains every word. Mistakes are printed as FILE:LINE: problem, and then nothing is
written.
"""
import json
import re
import sys
import tomllib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SIZE = 200  # dots in each direction
VALUES = re.findall(r'VALUE\("([^"]+)"', (ROOT / "ui/src/face.c").read_text(encoding="utf-8"))
FONTS = ["small", "normal", "bold", "large", "digits 32", "digits 40", "digits 56"]
SYMBOLS = ["bell", "crossed bell", "timer", "stopwatch", "muted", "missed", "wifi", "bluetooth"]
CONDITIONS = ["clock", "info", "alarm", "snoozed", "dst"]
ALIGNS = ["left", "center", "right"]
SHOWS = ["hour", "minute", "second hour", "second minute"]
COLORS = ["black", "white"]


class Wrong(Exception):
    pass


def options(words):
    return "Possible: " + ", ".join(words)


def c_name(word):
    return "FACE_" + word.upper().replace(" ", "_")


def choice(words):
    def check(value):
        if value not in words:
            raise Wrong(f"unknown word {json.dumps(value, ensure_ascii=False)}. {options(words)}")
        return value

    return check


def number(low, high, halves=False):
    def check(value):
        good = isinstance(value, int) and not isinstance(value, bool)
        if halves and isinstance(value, float):
            good = value * 2 == int(value * 2)
        if not good:
            raise Wrong("must be a whole number" + (" or end in .5" if halves else ""))
        if not low <= value <= high:
            raise Wrong(f"must be between {low} and {high}")
        return value

    return check


def place(next_allowed=False):
    def check(value):
        if not isinstance(value, list) or len(value) != 2:
            raise Wrong("must be [x, y]")
        for i, v in enumerate(value):
            if i == 1 and next_allowed and v == "next":
                continue
            try:
                number(0, SIZE - 1)(v)
            except Wrong as e:
                raise Wrong(f"{'xy'[i]} {e}" + (', or y can be "next"' if i == 1 and next_allowed else "")) from None
        return value

    return check


def text(value):
    if not isinstance(value, str) or not value:
        raise Wrong("must be a text in quotes")
    for name in re.findall(r"{([^}]*)}", value):
        if name not in VALUES:
            raise Wrong(f"unknown value {{{name}}}. {options(VALUES)}")
    rest = re.sub(r"{[^}]*}", "", value)
    if "{" in rest or "}" in rest:
        raise Wrong("a brace is missing")
    if re.search(r"[^\W\d_]", rest):
        raise Wrong("words outside braces cannot be translated. Only values, digits and signs are possible")
    return value


def flag(value):
    if not isinstance(value, bool):
        raise Wrong("must be true or false")
    return value


def conditions(value):
    words = [value] if isinstance(value, str) else value
    if not isinstance(words, list) or not words:
        raise Wrong('must be a condition such as "info", or a list of them')
    for w in words:
        if not isinstance(w, str) or w.removeprefix("not ") not in CONDITIONS:
            raise Wrong(f'unknown condition "{w}". {options(CONDITIONS)}, each also with "not " before it')
        if "not " + w in words:
            raise Wrong(f'"{w}" and "not {w}" never hold together')
    return words


def font(value):
    words = [value] if isinstance(value, str) else value
    if not isinstance(words, list) or not 1 <= len(words) <= 3:
        raise Wrong("must be a font, or a list of up to three")
    for w in words:
        choice(FONTS)(w)
    return words


def hours(value):
    if value not in (12, 24) or isinstance(value, bool):
        raise Wrong("must be 12 or 24")
    return value


def box_texts(value):
    if not isinstance(value, list) or not 1 <= len(value) <= 3:
        raise Wrong("must be a list of up to three texts")
    for t in value:
        if not isinstance(t, dict):
            raise Wrong('each must look like { text = "{day}", font = "bold", y = 2 }')
        for key in t:
            if key not in ("text", "font", "y"):
                raise Wrong(f'unknown property "{key}". {options(["text", "font", "y"])}')
        for key, check in (("text", text), ("font", choice(FONTS)), ("y", number(0, SIZE))):
            if key not in t:
                raise Wrong(f'"{key}" is missing')
            try:
                check(t[key])
            except Wrong as e:
                raise Wrong(f"{key}: {e}") from None
    return value


REQUIRED = object()
WHEN = {"when": (conditions, [])}
COLOR = {"color": (choice(COLORS), "black")}
CENTER = {"at": (place(), REQUIRED)}
RADIUS = {"radius": (number(1, 100), REQUIRED)}
DISTANCE = number(0, 100)
# Element: properties with their check and starting value
ELEMENTS = {
    "text": {"text": (text, REQUIRED), "at": (place(True), REQUIRED), "align": (choice(ALIGNS), "left"),
             "font": (font, ["normal"]), "width": (number(1, SIZE), SIZE), "wrap": (flag, False),
             "step": (number(0, SIZE), 16), "invert": (conditions, [])},
    "row": {"left": (text, REQUIRED), "right": (text, REQUIRED), "at": (place(True), REQUIRED),
            "width": (number(1, SIZE), REQUIRED), "font": (font, ["normal"]), "step": (number(0, SIZE), 16)},
    "symbol": {"name": (choice(SYMBOLS), REQUIRED), **CENTER, "align": (choice(ALIGNS), "left")},
    "marks": {**CENTER, "align": (choice(["left", "right"]), "left"), "per_row": (number(1, 4), 4)},
    "line": {"from": (place(), REQUIRED), "to": (place(), REQUIRED), "width": (number(1, 20), 1), **COLOR},
    "box": {**CENTER, "align": (choice(ALIGNS), "left"), "width": (number(3, SIZE), 0),
            "height": (number(3, SIZE), REQUIRED), "round": (number(0, 3), 0), "texts": (box_texts, [])},
    "disc": {**CENTER, **RADIUS, **COLOR},
    "ticks": {**CENTER, "count": (number(1, 360), REQUIRED), "except": (number(2, 360), 0),
              "from": (DISTANCE, REQUIRED), "to": (DISTANCE, REQUIRED), "width": (number(1, 20), 1), **COLOR},
    "numbers": {**CENTER, **RADIUS, "count": (number(1, 60), 12), "step": (number(1, 60), 1),
                "font": (font, ["small"])},
    "hand": {"shows": (choice(SHOWS), REQUIRED), **CENTER, "hours": (hours, 12), "length": (number(1, 100), REQUIRED),
             "tail": (DISTANCE, 0), "width": (number(1, 30, True), REQUIRED), "tip": (number(0.5, 30, True), None),
             "edge": (number(0, 10, True), 0), **COLOR},
    "zone_dial": {**CENTER, "radius": (number(12, 100), REQUIRED), "hours": (hours, 12)},
    "moon": {**CENTER, "radius": (number(3, 100), REQUIRED)},
    "moon_days": {**CENTER, **RADIUS},
}


class File:
    """One file, with the line of every header and property, which tomllib does not tell."""

    def __init__(self, path, folder, mistakes):
        self.name = str(path.relative_to(folder))
        self.mistakes = mistakes
        self.headers, self.lines = [], {}
        self.data = None
        try:
            source = path.read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError) as e:
            self.wrong(1, f"cannot be read as UTF-8 text: {e}")
            return
        try:
            self.data = tomllib.loads(source)
        except tomllib.TOMLDecodeError as e:
            where = re.search(r" \(at (?:line (\d+), column \d+|end of document)\)", str(e))
            line = int(where[1]) if where and where[1] else len(source.splitlines())
            self.wrong(line, re.sub(r" \(at .*\)", "", str(e)))
            return
        seen = {}
        header = None
        for n, line in enumerate(source.splitlines(), 1):
            if m := re.match(r"\s*\[\[\s*([^\[\]]+?)\s*\]\]", line):
                kind = m[1].strip("\"'")
                header = (kind, seen.get(kind, 0))
                seen[kind] = header[1] + 1
                self.headers.append((kind, header[1], n))
            elif m := re.match(r"\s*\[\s*([^\[\]{]+?)\s*\]\s*(#.*)?$", line):
                header = (m[1].strip("\"'"), None)
                self.lines[header] = n
            elif m := re.match(r"\s*[\"']?([\w-]+)[\"']?\s*=", line):
                self.lines.setdefault((header, m[1]), n)

    def wrong(self, line, problem):
        self.mistakes.append((self.name, line, problem))

    def elements(self, allow_use):
        """Checked elements in the order of the file, as (kind, properties, line)."""
        result = []
        listed = {kind for kind, _, _ in self.headers}
        for key, value in self.data.items():
            if key in ELEMENTS or key == "use":
                if key not in listed:
                    line = self.lines.get((key, None), self.lines.get((None, key), 1))
                    self.wrong(line, f"write [[{key}]] with two brackets on each side")
        for kind, index, line in self.headers:
            if kind == "use" and allow_use:
                known = {"part": (lambda v: v, REQUIRED), **WHEN}
            elif kind in ELEMENTS:
                known = {**ELEMENTS[kind], **WHEN}
            else:
                extra = ["use"] if allow_use else []
                self.wrong(line, "a part cannot use another part" if kind == "use" else
                           f'unknown element "{kind}". {options([*ELEMENTS, *extra])}')
                continue
            given, checked, good = self.data[kind][index], {}, True
            for key, value in given.items():
                at = self.lines.get(((kind, index), key), line)
                if key not in known:
                    self.wrong(at, f'unknown property "{key}" of {kind}. {options(known)}')
                    good = False
                    continue
                try:
                    checked[key] = known[key][0](value)
                except Wrong as e:
                    self.wrong(at, f"{key}: {e}")
                    good = False
            for key, (_, start) in known.items():
                if key not in given:
                    if start is REQUIRED:
                        self.wrong(line, f'"{key}" of {kind} is missing')
                        good = False
                    checked[key] = start
            if good:
                good = self.fits(kind, checked, line)
            if good:
                result.append((kind, checked, line))
        return result

    def fits(self, kind, e, line):
        """Elements whose size is known must be inside the screen."""
        if kind == "ticks" and e["from"] > e["to"]:
            return self.wrong(line, "from: must not be larger than to")
        if kind == "text" and e["wrap"] and e["width"] == SIZE:
            return self.wrong(line, "a text with wrap needs a width")
        if kind == "box" and not e["width"] and not e["texts"]:
            return self.wrong(line, "a box without texts needs a width")
        if kind == "row" or kind == "box":
            x, y = e["at"]
            w, h = e["width"], e.get("height", 1)
            left = x - w + 1 if e.get("align") == "right" else x - w // 2 if e.get("align") == "center" else x
            if left < 0 or left + w > SIZE or y != "next" and y + h > SIZE:
                return self.wrong(line, f"{kind} leaves the screen, which has {SIZE} dots in each direction")
        reach = e.get("radius", 0)
        if kind == "ticks":
            reach = e["to"]
        if kind == "hand":
            reach = max(e["length"], e["tail"]) + int(e["edge"] + 0.5)
        if reach and not all(reach <= v <= SIZE - 1 - reach for v in e["at"]):
            return self.wrong(line, f"{kind} leaves the screen: it reaches {reach} dots from {e['at']}")
        return True


def files(folder):
    return sorted(p for p in folder.glob("*.toml") if not p.name.startswith("."))  # editors hide files there


def load(folder):
    """All faces as (number, name, file, elements), or the mistakes."""
    mistakes, faces, parts = [], [], {}
    for path in files(folder / "parts"):
        f = File(path, folder, mistakes)
        if f.data is None:
            parts[path.stem] = []
            continue
        for key in f.data:
            if (None, key) in f.lines:
                f.wrong(f.lines[None, key], f'unknown property "{key}". A part has only elements')
        parts[path.stem] = [(f.name, *e) for e in f.elements(False)]
    for path in files(folder):
        f = File(path, folder, mistakes)
        if f.data is None:
            continue
        for key in f.data:
            if (None, key) in f.lines and key not in ("number", "name", "use", *ELEMENTS):
                f.wrong(f.lines[None, key], f'unknown property "{key}". {options(["number", "name"])}, or an element')
        head = {}
        for key, check in (("number", number(0, 255)), ("name", None)):
            value, line = f.data.get(key), f.lines.get((None, key), 1)
            try:
                if value is None:
                    raise Wrong("is missing")
                if check:
                    check(value)
                elif not isinstance(value, str) or not value.strip():
                    raise Wrong("must be a text in quotes")
                head[key] = value
            except Wrong as e:
                f.wrong(line, f"{key}: {e}")
        for other in faces:
            for key, old in (("number", other[0]), ("name", other[1])):
                if key in head and head[key] == old:
                    f.wrong(f.lines[None, key], f"{key}: {other[2]} has the same")
        elements = []
        for kind, e, line in f.elements(True):
            if kind != "use":
                elements.append((f.name, kind, e, line))
            elif e["part"] not in parts:
                f.wrong(line, f"part: there is no {json.dumps(e['part'])}. {options(parts)}")
            else:
                for name, k, properties, at in parts[e["part"]]:
                    elements.append((name, k, {**properties, "when": [*properties["when"], *e["when"]]}, at))
        if not f.headers and not any(key in ELEMENTS or key == "use" for key in f.data):
            f.wrong(1, "a face needs at least one element")
        faces.append((head.get("number"), head.get("name"), f.name, elements))
    if not mistakes and not any(f[0] == 0 for f in faces):
        mistakes.append((".", 0, "no face has number 0, which is shown while the clock is not set"))
    return sorted(faces, key=lambda f: -1 if f[0] is None else f[0]), mistakes


# ---- C ----


def c_text(value):
    return '"' + "".join(chr(b) if 32 <= b < 127 and b not in (34, 92) else f"\\{b:03o}" for b in value.encode()) + '"'


def c_conditions(words):
    yes = "|".join(c_name(w) for w in words if not w.startswith("not ")) or "0"
    no = "|".join(c_name(w[4:]) for w in words if w.startswith("not ")) or "0"
    return yes, no


def c_element(name, kind, e, line):
    f = {"source": c_text(f"{name}:{line}"), "kind": c_name(kind)}
    f["when"], f["when_not"] = c_conditions(e["when"])
    if e.get("invert"):
        f["invert"] = c_conditions(e["invert"])[0]
    x, y = e["at"] if "at" in e else e["from"]
    f["x"], f["y"] = x, "FACE_NEXT" if y == "next" else y
    if "font" in e:
        f["font"] = "{" + ", ".join(c_name(w) for w in e["font"]) + "}"
        f["fonts"] = len(e["font"])
    if kind == "text":
        f["text"] = c_text(e["text"])
        f["wrap"] = str(e["wrap"]).lower()
    if kind == "row":
        f["text"], f["right"] = c_text(e["left"]), c_text(e["right"])
    if kind == "symbol":
        f["symbol"] = c_name(e["name"])
    if kind == "hand":
        f["shows"] = c_name(e["shows"])
        f["from"], f["to"] = -e["tail"], e["length"]
        f["thick2"] = int(2 * e["width"])
        f["tip2"] = int(2 * (e["tip"] if e["tip"] is not None else e["width"]))
        f["edge2"] = int(2 * e["edge"])
    elif kind in ("ticks", "line"):
        f["thick2"] = 2 * e["width"]
        if kind == "line":
            f["x2"], f["y2"] = e["to"]
        else:
            f["from"], f["to"] = e["from"], e["to"]
    elif "width" in e:
        f["width"] = e["width"]
    if "align" in e:
        f["align"] = c_name(e["align"])
    if e.get("color") == "white":
        f["white"] = "true"
    for key in ("height", "radius", "count", "except", "step", "hours", "round", "per_row"):
        if key in e:
            f[key] = e[key]
    if kind == "box":
        f["texts"] = len(e["texts"])
    yield "    {" + ", ".join(f".{k} = {v}" for k, v in f.items() if v not in (0, "0", "false")) + "},\n"
    for t in e.get("texts", []):
        yield f"    {{.text = {c_text(t['text'])}, .font = {{{c_name(t['font'])}}}, .fonts = 1, .y = {t['y']}}},\n"


def tables(faces):
    out = "// Generated by tools/gen_faces.py from ui/faces. Do not edit.\n#include \"face.h\"\n\n"
    listed = ""
    for n, _, name, elements in faces:
        rows = [row for e in elements for row in c_element(*e)]
        out += f"static const face_element face_{n}[] = {{ // {name}\n{''.join(rows)}}};\n\n"
        listed += f"    {{{n}, face_{n}, {len(rows)}}},\n"
    return out + f"static const face all[] = {{\n{listed}}};\nconst face_list faces_built = {{all, {len(faces)}}};\n"


def names(faces):
    rows = "".join(f"    {{{n}, {c_text(name)}}},\n" for n, name, _, _ in faces)
    return ('// Generated by tools/gen_faces.py from ui/faces. Do not edit.\n#include "sedum/faces.h"\n\n'
            f"const sed_face sed_faces[] = {{\n{rows}}};\nconst int sed_face_count = {len(faces)};\n")


def texts(faces):
    return "".join(f'#line 1 "ui/faces/{file}"\nN_({c_text(name)})\n' for _, name, file, _ in faces)


def main():
    writers = {"--tables": tables, "--names": names, "--texts": texts}
    if len(sys.argv) != 4 or sys.argv[2] not in writers:
        sys.exit(__doc__)
    folder = Path(sys.argv[1]).resolve()
    faces, mistakes = load(folder)
    if mistakes:
        for name, line, problem in sorted(mistakes):
            print(f"{folder / name}:{line}: {problem}", file=sys.stderr)
        sys.exit(1)
    Path(sys.argv[3]).write_text(writers[sys.argv[2]](faces), encoding="utf-8")


if __name__ == "__main__":
    main()
