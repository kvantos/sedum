---

description: "Task list for the daily clock"
---

# Tasks: Daily Clock

**Input**: Design documents from `/specs/001-daily-clock/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: required by the constitution (principle III). In each phase, write the tests first and see them fail.

**Organization**: by user story. Each story is first finished in the simulator; the board phases follow.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: can be done in parallel (different files, no open dependency)
- **[Story]**: the user story in spec.md

---

## Phase 1: Setup

**Purpose**: everything builds, with nothing in it yet

- [x] T001 Create the folders from plan.md and extend `.gitignore` (build folders, `sdkconfig`, `managed_components/`)
- [x] T002 Download LVGL v9.6.1 and Unity v2.7.0 into `third_party/` with `cmake/deps.cmake`, with checksums
- [x] T003 [P] Create `core/CMakeLists.txt`, `ui/CMakeLists.txt` and `platform/CMakeLists.txt`, usable both as plain CMake libraries and as ESP-IDF components
- [x] T004 [P] Create `tests/CMakeLists.txt` with CTest, one program per test file, and warnings as errors for project code
- [x] T005 [P] Create `sim/CMakeLists.txt` and `sim/main.c`, opening a 200×200 window enlarged three times
- [x] T006 [P] Add `.clang-format` and a CI workflow in `.github/workflows/ci.yml` for tests and simulator

---

## Phase 2: Foundation

**Purpose**: parts needed by every story

**⚠️ CRITICAL**: no story can start before this phase is complete

- [x] T007 Define state, events and effects in `core/include/sedum/sedum.h` as in contracts/core.md; check at build time that the state fits the retained memory
- [x] T008 [P] Define the interfaces in `platform/include/sedum/platform.h` as in contracts/platform.md
- [x] T009 [P] Tests for steady time in `tests/test_timers.c`, `tests/test_stopwatch.c` and `tests/test_alerts.c`: clock corrections forward and back, restart, unknown time
- [x] T010 Implement steady time in `core/src/sedum.c`
- [x] T011 [P] Tests for button recognition in `tests/test_buttons.c`: short press, 1 s hold, 3 s SET hold, repeat, press that wakes the device, action on press or release
- [x] T012 Implement button recognition in `core/src/sedum.c`
- [x] T013 [P] Tests for calendar functions in `tests/test_calendar.c`: leap years, month ends, weekdays
- [x] T014 Implement calendar functions in `core/src/calendar.c`
- [x] T015 Implement the event function, app order, holding FUNCT, and the 2-minute return in `core/src/sedum.c`, with tests in `tests/test_navigation.c`
- [x] T016 [P] Write `tools/gen_font.py` and generate the fonts chosen in research.md R16, plus the symbols, into `ui/fonts/`, with sources in `ui/fonts/README.md` and both licence files
- [x] T017 [P] Write `tools/gen_i18n.py` and `core/src/i18n.c` with `_()` for all screen text from the start, run it during the build, and test lookup, contexts, missing and uncertain entries in `tests/test_i18n.c`
- [x] T018 Implement drawing into a 1-bit picture in `ui/src/ui.c`, and picture comparison in `tests/screens/`. Keep the space for top bar and labels free from the start, and compare only the app's own area until US6 and US7 add them
- [x] T019 Connect core and screens in `sim/main.c`: four keys, simulated time, and files as storage in `sim/storage.c`

**Checkpoint**: the simulator moves through four empty apps with FUNCT

---

## Phase 3: User Story 1 - Time and conditions at a glance (P1) 🎯 MVP

**Goal**: the main screen with all its values, updating by itself

**Independent Test**: set time and zones through a stored file, let simulated minutes pass, check all values

- [x] T020 [P] [US1] Write `tools/gen_tz.py`, creating `core/src/tz_data.c` and the expected changes for 2027–2036 in `tests/data/tz_expected.csv`
- [x] T021 [P] [US1] Tests in `tests/test_timezone.c`: every expected change for all 418 places (SC-009), and the special cases in research.md R12
- [x] T022 [US1] Implement zones and daylight saving in `core/src/timezone.c`, including `ClockSettings.home_dst` and `ClockSettings.second_dst` from data-model.md
- [x] T023 [P] [US1] Tests for Main in `tests/test_main_app.c`: other day in the second zone, DST ON/OFF, absent sensor, unknown time, next wake-up at each minute
- [x] T024 [US1] Implement Main's values and REFRESH in `core/src/view.c`, including `Status.temperature`, `Status.humidity`, `Status.battery_percent` and `Status.clock_known` from data-model.md
- [x] T025 [US1] Draw Main in `ui/src/screens.c`, including AM and PM, with approved pictures for normal, unset, absent-sensor, low-battery and muted states
- [x] T026 [US1] Add sensor and battery keys (C, B) in `sim/main.c`

**Checkpoint**: Main works in the simulator

---

## Phase 4: User Story 2 - Set the device with its buttons (P1)

**Goal**: all settings changed and kept, with only four buttons

**Independent Test**: from an unset device, set everything with four keys, restart, and find it kept

- [x] T027 [P] [US2] Tests for the shared settings screen in `tests/test_settings.c`: step, repeat, OK, BACK, limits, 2-minute drop, settings of the current app
- [x] T028 [P] [US2] Tests for stored records in `tests/test_storage.c`: round trip, damaged record, unknown version
- [x] T029 [US2] Implement the shared settings and editing logic in `core/src/fields.c`
- [x] T030 [US2] Implement stored records in `core/src/records.c`
- [x] T031 [US2] Add Main's settings in `core/src/fields.c`: time, date, `ClockSettings.home_zone`, `ClockSettings.second_zone`, `ClockSettings.hour_format`, `ClockSettings.date_format`, `ClockSettings.temperature_unit`, `ClockSettings.week_start`, `DeviceSettings.volume` and `DeviceSettings.update_interval` from data-model.md
- [x] T032 [US2] Implement zone choice by region and place in `core/src/fields.c`
- [x] T033 [US2] Draw settings, editing and zone choice in `ui/src/screens.c`, with approved pictures

**Checkpoint**: a new device can be set up completely in the simulator

---

## Phase 5: User Story 3 - Alarms (P1)

**Goal**: up to 10 alarms of every repeat type, with alerts

**Independent Test**: one alarm of each type rings at its simulated moment

- [x] T034 [P] [US3] Tests for the next ring in `tests/test_alarm_rules.c`: all repeat types, 31st in short months, 29 February, skipped and repeated hour, clock moved forward and back, zone changed
- [x] T035 [P] [US3] Tests for alerts in `tests/test_alerts.c`: stop, snooze, unanswered, missed, two at once, alert during editing, late event, snoozed alert after an unexpected restart
- [x] T036 [US3] Implement alarm rules in `core/src/alarm.c`, including `Alarm.hour`, `Alarm.minute`, `Alarm.enabled`, `Alarm.repeat`, `Alarm.weekdays`, `Alarm.date` and `Alarm.month_day` from data-model.md
- [x] T037 [US3] Implement the shared alert path in `core/src/alert.c`, including `Alert.source`, `Alert.due`, `Alert.state` and `Alert.auto_snoozes` from data-model.md
- [x] T038 [US3] Implement the alarm list, adding, editing and deleting with confirmation in `core/src/sedum.c` and `core/src/fields.c`, and the `DeviceSettings.snooze_minutes` setting from data-model.md
- [x] T039 [US3] Draw the alarm list, alarm editing and the alert with `ui/src/screens.c`, with approved pictures
- [x] T040 [US3] Show next, snoozed and missed alarms on Main in `core/src/view.c`
- [x] T041 [US3] Calculate alert patterns in `platform/src/tone.c`, play them on the PC, and add the J key in `sim/main.c`

**Checkpoint**: P1 stories complete in the simulator

---

## Phase 6: User Story 4 - Timers (P2)

**Goal**: three timers at once, running in the background

**Independent Test**: three timers end at their moments while other apps are open

- [x] T042 [P] [US4] Tests in `tests/test_timers.c`: three at once, pause, reset, clock change, restart with a timer that ended meanwhile
- [x] T043 [US4] Implement timers and their settings in `core/src/timers.c`, including `Timer.default_length`, `Timer.length`, `Timer.state`, `Timer.end` and `Timer.remaining` from data-model.md
- [x] T044 [US4] Draw timers in `ui/src/screens.c` and the running mark on Main in `ui/src/screens.c`, with approved pictures

**Checkpoint**: timers work in the simulator

---

## Phase 7: User Story 5 - Stopwatch (P2)

**Goal**: exact times and laps

**Independent Test**: simulated presses at known moments give exact results

- [x] T045 [P] [US5] Tests in `tests/test_stopwatch.c`: result equals press moments, continue, laps, full list, reset only when stopped, app change, clock change
- [x] T046 [US5] Implement the stopwatch in `core/src/timers.c`, including `Stopwatch.state`, `Stopwatch.started`, `Stopwatch.collected` and `Stopwatch.laps` from data-model.md
- [x] T047 [US5] Draw the stopwatch and laps in `ui/src/screens.c` and the running mark on Main in `ui/src/screens.c`, with approved pictures

**Checkpoint**: stopwatch works in the simulator

---

## Phase 8: User Story 6 - Button labels (P2)

**Goal**: every button job is named on the screen

**Independent Test**: labels and real button jobs agree on every screen and in every state

- [x] T048 [P] [US6] Test in `tests/test_labels.c` that visits every screen and state: a button has a label exactly when it has a job, and every word fits
- [x] T049 [US6] Give each app its labels in `core/src/view.c`, with the mark for hold jobs
- [x] T050 [US6] Draw labels at the positions from `sim/layout.h` in `ui/src/ui.c`

**Checkpoint**: the device can be used without instructions

---

## Phase 9: User Story 7 - Top bar (P2)

**Goal**: time, date, battery level and wireless status on every screen except Main

**Independent Test**: the bar is present and correct on every screen except Main

- [x] T051 [P] [US7] Tests in `tests/test_topbar.c`: present on every screen except Main, minute change during the stopwatch, unset clock, low battery, `Status.wifi_on` and `Status.bluetooth_on` from data-model.md, and minute updates with a longer `DeviceSettings.update_interval`
- [x] T052 [US7] Provide the bar's values for all apps in `core/src/view.c`, including `Status.wifi_on` and `Status.bluetooth_on` from data-model.md
- [x] T053 [US7] Draw the bar in `ui/src/ui.c`, and the battery and wireless symbols on Main in `ui/src/screens.c`, with approved pictures
- [x] T054 [US7] Add the wireless keys (W, L) in `sim/main.c`

**Checkpoint**: all screens are complete in English

---

## Phase 10: User Story 9 - Languages (P2)

**Goal**: all screens in English, Russian, French, Spanish and German

**Independent Test**: every screen in every language, with nothing cut off or untranslated

- [x] T055 [P] [US9] Test in `tests/test_languages.c`: every screen in every language fits, nothing is missing from the fonts; that every entry of `po/sedum.pot` is translated in `tests/test_tools.py`, and that the choice is kept in `tests/test_i18n.c`
- [x] T056 [US9] Add `ClockSettings.language` from data-model.md to Main's settings in `core/src/fields.c`, and use it in every view
- [x] T057 [P] [US9] Add place names from CLDR to `tools/gen_tz.py`, creating `core/src/city_names.c`, with the licence in `core/src/city_names.LICENSE`
- [x] T058 [US9] Create `po/sedum.pot` and translate `po/ru.po`, `po/fr.po`, `po/es.po` and `po/de.po`, each with `X-Checked-By` in its header
- [x] T059 [US9] Explain in `po/README.md` how to correct a translation or add a language
- [ ] T060 [US9] Maintainer checks `po/ru.po`

**Checkpoint**: everything is complete in the simulator. **Maintainer tries the simulator here.**

---

## Phase 10a: Changes after trying the simulator, and User Story 10 (P3)

- [x] T081 Show months by name by default (FR-047) in `core/src/view.c` and `core/src/fields.c`, and the date before the time in the top bar
- [x] T082 Name the next timer on the − button, such as `→TIMER 2`, in `core/src/view.c`
- [x] T083 [US10] Tests for faces, moon and dates in `tests/test_main_app.c`, `tests/test_settings.c` and `tests/test_languages.c`
- [x] T084 [US10] Add `ClockSettings.face` from data-model.md to Main's settings in `core/src/fields.c` and the stored record
- [x] T085 [US10] Calculate the phase of the moon in `core/src/calendar.c`, and the side of the equator in `tools/gen_tz.py`
- [x] T086 [US10] Draw the faces and the moon in `ui/src/dial.c`, with approved pictures
- [x] T087 [US10] Maintainer tries the faces in the simulator
- [x] T088 [US10] Show the day of the moon as dots and, after −, as a number, in `core/src/calendar.c` and `ui/src/dial.c`
- [x] T089 [US10] INFO on −: the face without hands, with both places and times, in `core/src/sedum.c` and `ui/src/dial.c`
- [x] T090 [US10] TURN on +: turned picture on every screen with labels beside their buttons, in `ui/src/ui.c`, stored in `DeviceSettings.turned`
- [x] T091 Label SET as EDIT in lists and SET in an open field, in `core/src/view.c`
- [x] T092 [US10] Smaller rounded window for weekday and day, and whole degrees and humidity in one line, in `ui/src/dial.c`
- [x] T093 [US10] Maintainer tries turning, INFO and the moon's days in the simulator
- [x] T094 [US10] Calendar on + with the days of alarms, in `core/src/alarm.c`, `core/src/view.c` and `ui/src/screens.c`
- [x] T095 [US10] Move turning the picture to the setting Rotation, in `core/src/fields.c`
- [x] T096 [US10] Date of the second timezone, DST only while it is on, and no label for refreshing, in `core/src/view.c`
- [x] T097 [US10] On faces with hands, a bell or crossed bell in the dial, and temperature with humidity in a corner, in `ui/src/dial.c`
- [x] T098 More memory for LVGL, and tests that fail before it runs out, in `ui/lv_conf.h` and `ui/src/ui.c`
- [ ] T099 [US10] Maintainer tries the calendar in the simulator

---

## Phase 11: Board basics and measurements

**Purpose**: test the hardware assumptions before relying on them. Needs the board with the two added buttons.

- [ ] T061 Create `boards/waveshare_s3_epaper_154_v2/` with `board.cmake`, `pins.h`, `layout.h`, `sdkconfig.defaults` and `partitions.csv`, and board selection in the root `CMakeLists.txt`
- [ ] T062 Write the button test program in `tools/button_test/`, showing each press over USB; maintainer confirms all four buttons
- [ ] T063 [P] Write the clock chip driver in `drivers/pcf85063/`: time, time lost, alarm, interrupt
- [ ] T064 [P] Write the climate sensor driver in `drivers/shtc3/`, with its checksum
- [ ] T065 [P] Write the e-paper driver in `drivers/ssd1681/`: full and partial update, and partial update after power off
- [ ] T066 [P] Write the codec driver in `drivers/es8311/`, playing the patterns from `platform/src/tone.c`
- [ ] T067 Measure S1–S5 from research.md with a small program in `tools/spikes/`; record results in `specs/001-daily-clock/hardware-checks.md` and change the plan where an assumption fails

**Checkpoint**: all five assumptions are confirmed, or the plan is changed

---

## Phase 12: User Story 8 - Carry it for days (P3), and the device program

**Goal**: everything from the simulator runs on the board, sleeping between events

**Independent Test**: hardware checks in quickstart.md

- [x] T068 [P] [US8] Tests in `tests/test_power.c`: all three values of `DeviceSettings.update_interval`, "as of" with `Status.drawn_at` from data-model.md, sleep depth, next wake-up, power-off confirmation with and without running timers
- [x] T069 [US8] Implement update interval, sleep depth and power off in `core/src/sedum.c`, including `Status.drawn_at` from data-model.md
- [ ] T070 [US8] Connect the drivers to the interfaces in `boards/waveshare_s3_epaper_154_v2/board.c`, including battery percent
- [ ] T071 [US8] Write the three tasks in `main/app_main.c`, `main/display_task.c` and `main/sound_task.c`, with press moments taken in the interrupt
- [ ] T072 [US8] Implement stored records with NVS in `main/storage.c`
- [ ] T073 [US8] Implement deep and light sleep, retained state and picture, wake-up by press, and the backup wake-up in `main/sleep.c`
- [ ] T074 [US8] Correct stopwatch results with the clock chip in `main/press_time.c`
- [ ] T075 [US8] Switch off and on with the battery-hold pin in `boards/waveshare_s3_epaper_154_v2/board.c`

**Checkpoint**: the device runs on its battery

---

## Phase 13: Finish

- [ ] T076 [P] Write `README.md`: purpose, wiring of the two buttons, build steps, adding a board, licences
- [ ] T077 [P] Add the device build to `.github/workflows/ci.yml`
- [ ] T078 Do all hardware checks from quickstart.md and record them in `specs/001-daily-clock/hardware-checks.md`
- [ ] T079 Correct what the checks find, adding a test in `tests/` for each fault that can be tested on a PC
- [ ] T080 Maintainer uses the device for 7 days (SC-002, SC-005, SC-008) and approves it in `specs/001-daily-clock/hardware-checks.md`; only then does 002 start

---

## Dependencies & Execution Order

- Phase 1 → Phase 2 → US1 → US2 → US3. US2 needs Main to show its result; US3 needs the settings screen.
- US4 needs the alert path from US3. US5 needs only Phase 2 and US1.
- US6, US7 and US9 come after US1–US5, because their tests visit every screen.
- Phase 11 needs only Phase 1 and the wired board, so it can run beside Phases 3–10.
- US8 needs all other stories and Phase 11. Finish needs everything.

### Parallel examples

- Phase 2: T009, T011, T013 and T016
- US1: T020 and T023. US2: T027 and T028. US3: T034 and T035
- Phase 11: T063, T064, T065 and T066

## Implementation Strategy

1. **First result**: Phases 1–3, the main screen in the simulator.
2. **Useful clock**: US2 and US3, in the simulator.
3. **Complete in the simulator**: US4–US7 and US9. The maintainer tries it and asks for changes while they are cheap.
4. **On the board**: Phase 11, then US8 and Finish.

Commit after each task or small group of tasks.
