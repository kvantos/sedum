# Implementation Plan: Layout Files for Main

**Branch**: `002-screen-layouts` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

Each face of Main becomes one TOML file in `ui/faces/`. During the build, `tools/gen_faces.py` checks the files and
turns them into C tables, as already happens with the translations. One small interpreter, `ui/src/face.c`, draws a
table. The simulator watches the files and loads a changed one without a restart. Before that, hands, ticks and circles
get smoother edges, and the pictures approved with them are the base that the layout files must reproduce.

## Technical Context

**Language/Version**: C17; Python 3.11 or later for the generator (its `tomllib` reads TOML)

**Primary Dependencies**: none new. LVGL 9.6.1 for fonts and the other screens, SDL2 for the simulator

**Storage**: unchanged. The clock record already stores the face as one byte, and that byte becomes the face's number

**Testing**: Unity programs and `tests/test_tools.py`, run by CTest; approved pictures in `tests/screens/`

**Target Platform**: ESP32-S3 and Linux

**Project Type**: firmware with a desktop simulator

**Performance Goals**: saved change visible in the simulator within 1 s; on the board at most 20 ms more for a drawing

**Constraints**: whole numbers only, so that PC and board draw the same picture; layouts are constant data in flash

**Scale/Scope**: 5 faces, about 15 kinds of elements, one screen of 200×200 dots

## Constitution Check

| Principle | Result |
|-----------|--------|
| I. Hardware-free core | Pass. The core knows only the number and name of each face. Drawing stays in `ui/`. |
| II. Board code separate | Pass. Layouts contain no board details; labels still come from the board's `layout.h`. |
| III. Every behavior has a test | Pass. Generator messages, all faces in all languages, and reloading are tested on the PC. |
| IV. Exact time | Pass. Not affected. |
| V. Low power | Pass. No new wake-ups. Drawing time is measured on the board. |
| VI. Offline and private | Pass. |
| VII. Simplicity | Pass. One generator and one interpreter replace `dial.c` and the digital face. No new dependency. |
| Workflow: next feature only after the current one works on the board | **Exception**, see below. |

Checked again after the design: no change.

## Project Structure

```text
ui/faces/               one file per face, README.md describes every word
ui/faces/parts/         parts that several faces share
ui/src/face.h           what a face consists of (no LVGL, so that the simulator can compile a table by itself)
ui/src/face.c           draws a face
ui/src/pixels.c/.h      hands, ticks, circles, boxes and text, straight into the picture
tools/gen_faces.py      checks the files and writes C
sim/live.c/.h           loads changed files while the simulator runs
tests/test_faces.c      numbers, unknown faces, order of elements
tests/test_live.c       reloading, and keeping the last good look
tests/data/faces/       files with one mistake each, and the expected messages
```

`ui/src/dial.c` and the face code in `ui/src/screens.c` disappear.

## Complexity Tracking

| Exception | Why | Simpler alternative, and why not |
|-----------|-----|----------------------------------|
| Built before feature 001 works on the board | The maintainer decided so on 2027-01-01: the design work on Main should not be done twice, and this feature needs only the simulator. Feature 002 is complete only after its check on the board. | Waiting for the board: design changes would be written in C first and again as layouts. |
