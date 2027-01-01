# Tasks: Layout Files for Main

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md),
[contracts/layout-files.md](contracts/layout-files.md)

## Phase 1: Smoother lines

- [x] T001 Draw hands, ticks and circles by the rules of research R1 in `ui/src/pixels.c`, and use them in `ui/src/dial.c`
- [x] T002 Test that the dial is mirror-symmetric and lines keep their width, in `tests/test_pixels.c`
- [x] T003 Look at all faces at several times, then approve the pictures in `tests/screens/` as the base for SC-001

## Phase 2: Foundation

- [ ] T004 Describe faces and elements in `ui/src/face.h`
- [ ] T005 Write text straight into the picture in `ui/src/pixels.c`, equal to LVGL's output

## Phase 3: User Story 1 - Change a face by editing text (P1)

- [ ] T006 [US1] Generator for tables, names and translators' texts in `tools/gen_faces.py`
- [ ] T007 [US1] Interpreter for all elements in `ui/src/face.c`
- [ ] T008 [US1] The five faces in `ui/faces/*.toml`, with shared parts in `ui/faces/parts/`
- [ ] T009 [US1] Run the generator in `ui/CMakeLists.txt` and `core/CMakeLists.txt`; remove `ui/src/dial.c`
- [ ] T010 [US1] All approved pictures of Main reproduced without a different dot (SC-001)

## Phase 4: User Story 2 - Mistakes are found (P1)

- [ ] T011 [P] [US2] One file per kind of mistake with its expected message in `tests/data/faces/`, run by `tests/test_tools.py`
- [ ] T012 [US2] Checks and messages with file, line and possible words in `tools/gen_faces.py`
- [ ] T013 [US2] Name file and line of the element when a text is cut off or overlaps, in `ui/src/ui.c`

## Phase 5: User Story 3 - See a change at once (P2)

- [ ] T014 [US3] Tests for reloading and for keeping the last good look in `tests/test_live.c`
- [ ] T015 [US3] Watch, generate, compile and load in `sim/live.c`, and redraw from `sim/main.c`

## Phase 6: User Story 4 - Add a face (P3)

- [ ] T016 [US4] Settings and storage use numbers and names from the files, in `core/src/fields.c` and `core/src/records.c`
- [ ] T017 [US4] Tests for unknown numbers, order and a stored choice in `tests/test_faces.c`
- [ ] T018 [US4] `tests/test_languages.c` draws every face that exists, without naming them

## Phase 7: Documents and checks

- [ ] T019 Every word with an example in `ui/faces/README.md`, and a test that none is missing
- [ ] T020 `tools/update_po.sh` collects the names of faces
- [ ] T021 Full test run, build from a fresh clone, and random keys in the simulator
- [ ] T022 Maintainer changes a face and makes a new one with only `ui/faces/README.md` (SC-005)
- [ ] T023 On the board: drawing time, pictures and current from `quickstart.md` (SC-006)
