# Translations

Each language is one file: `ru.po` Russian, `fr.po` French, `es.po` Spanish, `de.po` German. English is in the code.

**Every file is a first draft until its header names someone in `X-Checked-By`.** Corrections from fluent speakers are
very welcome, and need no programming.

## Correct a translation

1. Open the file with a text editor or with [Poedit](https://poedit.net), and change the text in `msgstr`.
2. Write your name, or any name you like, in `X-Checked-By` if you have read the whole file.
3. Send a pull request.

Rules:

- The screen is small. Button words (`msgctxt "button"`) have up to 12 letters, weekdays two or three.
- Keep `%d` and `%s`. The device puts a number or a time there.
- SET, FUNCT, + and − are the names of the real buttons, so they stay as they are.
- `msgctxt` says where a word is used. The line `#:` names the source file.

## See it on the screen

```bash
cmake -S tests -B build-tests -G Ninja && cmake --build build-tests
ctest --test-dir build-tests -j4 --output-on-failure      # says which text is too long
mkdir -p /tmp/screens && build-tests/test_screens 1 /tmp/screens      # all screens: 1 ru, 2 fr, 3 es, 4 de
```

## Place names

The names of timezone places come from Unicode's CLDR data and are not in these files. Names too long for the screen
are shortened in `SHORTER` in `tools/gen_tz.py`.

## Add a language

Its letters must be in the fonts; see `TEXT` in `tools/gen_font.py`. Then copy a `.po` file and add the language to
`sed_language` in `core/include/sedum/sedum.h`, `sed_language_name()` in `core/src/i18n.c`, `LANGUAGES` in
`tools/gen_i18n.py` and `tools/gen_tz.py`, and `core/CMakeLists.txt`.

After changing English text in the code, run `tools/update_po.sh`.
