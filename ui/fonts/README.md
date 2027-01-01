# Fonts

Made with `tools/gen_font.py`, 1 bit per pixel. The results are committed, so building needs no font tools.

| Files | Made from | Licence |
|-------|-----------|---------|
| `sedum_text_12`, `sedum_text_14`, `sedum_bold_16`, `sedum_bold_24` | Terminus Font 4.49.1 by Dimitar Toshkov Zhekov, <https://terminus-font.sourceforge.net> | `LICENSE-Terminus.txt` |
| `sedum_digits_32`, `sedum_digits_40`, `sedum_digits_56` | Victor Mono Bold by Rune Bjørnerås, <https://github.com/rubjo/victor-mono>; digits and a few signs only | `LICENSE-VictorMono.txt` |
| `sedum_symbols` | drawings in `tools/gen_font.py` | as this project |

Both fonts use the SIL Open Font License 1.1. The converted fonts have names of their own, because "Terminus Font" is a
reserved name.

Terminus draws some Cyrillic letters in a handwritten style. Its own patches `alt/dv1.diff` and `alt/ij1.diff` change
д, в, и and й to the usual printed shapes, and are applied here.

To make them again: `tools/gen_font.py FOLDER_WITH_TERMINUS_BDF VictorMono-Bold.ttf` (needs Pillow).
