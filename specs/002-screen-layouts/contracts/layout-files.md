# Contract: Layout Files and Generator

## Files

The words, their meaning and an example of each are in [`ui/faces/README.md`](../../../ui/faces/README.md). A test
compares that document with the generator, so that no word is missing.

## Generator

```text
tools/gen_faces.py FOLDER --tables FILE.c    elements of all faces, for ui/
tools/gen_faces.py FOLDER --names FILE.c     numbers and names, for core/
tools/gen_faces.py FOLDER --texts FILE.c     names for the translators, used by tools/update_po.sh
```

- Exit code 0: the output is written and nothing is printed.
- Exit code 1: nothing is written. Every mistake is one line: `FILE:LINE: problem`. Unknown words are followed by the
  words that are possible.

## Simulator

- Watches `ui/faces/` and `ui/faces/parts/` while its window is open, and prints `Faces loaded.` or the mistakes.
- A new face, a new name or a new number appears only after a build, because the settings belong to the core.
- Runs with `--keys` do not watch the files.
