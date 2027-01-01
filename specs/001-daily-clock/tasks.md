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

- [ ] T001 Create the folders from plan.md and extend `.gitignore` (build folders, `sdkconfig`, `managed_components/`)
- [ ] T002 Add LVGL v9.6.1 and Unity v2.7.0 as submodules in `third_party/`
- [ ] T003 [P] Create `core/CMakeLists.txt`, `ui/CMakeLists.txt` and `platform/CMakeLists.txt`, usable both as plain CMake libraries and as ESP-IDF components
- [ ] T004 [P] Create `tests/CMakeLists.txt` with CTest, one program per test file, and warnings as errors for project code
- [ ] T005 [P] Create `sim/CMakeLists.txt` and `sim/main.c`, opening a 200×200 window enlarged three times
- [ ] T006 [P] Add `.clang-format` and a CI workflow in `.github/workflows/ci.yml` for tests and simulator

---

## Phase 2: Foundation

**Purpose**: parts needed by every story

**⚠️ CRITICAL**: no story can start before this phase is complete

- [ ] T007 Define state, events and effects in `core/include/sedum/sedum.h` as in contracts/core.md; check at build time that the state fits the retained memory
- [ ] T008 [P] Define the interfaces in `platform/include/sedum/platform.h` as in contracts/platform.md
- [ ] T009 [P] Tests for steady time in `tests/test_timebase.c`: clock corrections forward and back, restart, unknown time
- [ ] T010 Implement steady time in `core/src/timebase.c`
- [ ] T011 [P] Tests for button recognition in `tests/test_buttons.c`: short press, 1 s hold, 3 s SET hold, repeat, press that wakes the device, action on press or release
- [ ] T012 Implement button recognition in `core/src/buttons.c`
- [ ] T013 [P] Tests for calendar functions in `tests/test_calendar.c`: leap years, month ends, weekdays
- [ ] T014 Implement calendar functions in `core/src/calendar.c`
- [ ] T015 Implement the event function, app order, holding FUNCT, and the 2-minute return in `core/src/sedum.c`, with tests in `tests/test_navigation.c`
- [ ] T016 [P] Write `tools/gen_font.py` and generate the fonts chosen in research.md R16, plus the symbols, into `ui/fonts/`, with sources in `ui/fonts/README.md` and both licence files
- [ ] T017 Implement drawing into a 1-bit picture in `ui/src/ui.c`, and picture comparison in `tests/screens/`. Keep the space for top bar and labels free from the start, and compare only the app's own area until US6 and US7 add them
- [ ] T018 Connect core and screens in `sim/main.c`: four keys, simulated time, and files as storage in `sim/storage.c`

**Checkpoint**: the simulator moves through four empty apps with FUNCT

---

## Phase 3: User Story 1 - Time and conditions at a glance (P1) 🎯 MVP

**Goal**: the main screen with all its values, updating by itself

**Independent Test**: set time and zones through a stored file, let simulated minutes pass, check all values

- [ ] T019 [P] [US1] Write `tools/gen_tz.py`, creating `core/src/tz_data.c` and the expected changes for 2027–2036 in `tests/data/tz_expected.csv`
- [ ] T020 [P] [US1] Tests in `tests/test_timezone.c`: every expected change for all 418 places (SC-009), and the special cases in research.md R12
- [ ] T021 [US1] Implement zones and daylight saving in `core/src/timezone.c`, including `ClockSettings.home_dst` and `ClockSettings.second_dst` from data-model.md
- [ ] T022 [P] [US1] Tests for Main in `tests/test_main_app.c`: other day in the second zone, DST ON/OFF, absent sensor, unknown time, next wake-up at each minute
- [ ] T023 [US1] Implement Main's values and REFRESH in `core/src/app_main.c`, including `Status.temperature`, `Status.humidity`, `Status.battery_percent` and `Status.clock_known` from data-model.md
- [ ] T024 [US1] Draw Main in `ui/src/screen_main.c`, with approved pictures for normal, unset, absent-sensor, low-battery and muted states
- [ ] T025 [US1] Add sensor and battery keys (C, B) in `sim/main.c`

**Checkpoint**: Main works in the simulator

---

## Phase 4: User Story 2 - Set the device with its buttons (P1)

**Goal**: all settings changed and kept, with only four buttons

**Independent Test**: from an unset device, set everything with four keys, restart, and find it kept

- [ ] T026 [P] [US2] Tests for the shared settings screen in `tests/test_settings.c`: step, repeat, OK, BACK, limits, 2-minute drop, settings of the current app
- [ ] T027 [P] [US2] Tests for stored records in `tests/test_storage.c`: round trip, damaged record, unknown version
- [ ] T028 [US2] Implement the shared settings and editing logic in `core/src/settings.c`
- [ ] T029 [US2] Implement stored records in `core/src/records.c`
- [ ] T030 [US2] Add Main's settings in `core/src/app_main.c`: time, date, `ClockSettings.home_zone`, `ClockSettings.second_zone`, `ClockSettings.hour_format`, `ClockSettings.date_format`, `ClockSettings.temperature_unit`, `ClockSettings.week_start`, `DeviceSettings.volume` and `DeviceSettings.update_interval` from data-model.md
- [ ] T031 [US2] Implement zone choice by region and place in `core/src/zone_picker.c`
- [ ] T032 [US2] Draw settings, editing and zone choice in `ui/src/screen_settings.c`, with approved pictures

**Checkpoint**: a new device can be set up completely in the simulator

---

## Phase 5: User Story 3 - Alarms (P1)

**Goal**: up to 10 alarms of every repeat type, with alerts

**Independent Test**: one alarm of each type rings at its simulated moment

- [ ] T033 [P] [US3] Tests for the next ring in `tests/test_alarm_rules.c`: all repeat types, 31st in short months, 29 February, skipped and repeated hour, clock moved forward and back, zone changed
- [ ] T034 [P] [US3] Tests for alerts in `tests/test_alerts.c`: stop, snooze, unanswered, missed, two at once, alert during editing, late event, snoozed alert after an unexpected restart
- [ ] T035 [US3] Implement alarm rules in `core/src/alarm.c`, including `Alarm.hour`, `Alarm.minute`, `Alarm.enabled`, `Alarm.repeat`, `Alarm.weekdays`, `Alarm.date` and `Alarm.month_day` from data-model.md
- [ ] T036 [US3] Implement the shared alert path in `core/src/alert.c`, including `Alert.source`, `Alert.due`, `Alert.state` and `Alert.auto_snoozes` from data-model.md
- [ ] T037 [US3] Implement the alarm list, adding, editing and deleting with confirmation in `core/src/app_alarms.c`, and the `DeviceSettings.snooze_minutes` setting from data-model.md
- [ ] T038 [US3] Draw the alarm list, alarm editing and the alert in `ui/src/screen_alarms.c` and `ui/src/screen_alert.c`, with approved pictures
- [ ] T039 [US3] Show next, snoozed and missed alarms on Main in `core/src/app_main.c`
- [ ] T040 [US3] Play alert patterns on the PC in `sim/sound.c`, and add the J key in `sim/main.c`

**Checkpoint**: P1 stories complete in the simulator

---

## Phase 6: User Story 4 - Timers (P2)

**Goal**: three timers at once, running in the background

**Independent Test**: three timers end at their moments while other apps are open

- [ ] T041 [P] [US4] Tests in `tests/test_timers.c`: three at once, pause, reset, clock change, restart with a timer that ended meanwhile
- [ ] T042 [US4] Implement timers and their settings in `core/src/app_timers.c`, including `Timer.default_length`, `Timer.length`, `Timer.state`, `Timer.end` and `Timer.remaining` from data-model.md
- [ ] T043 [US4] Draw timers in `ui/src/screen_timers.c` and the running mark on Main in `ui/src/screen_main.c`, with approved pictures

**Checkpoint**: timers work in the simulator

---

## Phase 7: User Story 5 - Stopwatch (P2)

**Goal**: exact times and laps

**Independent Test**: simulated presses at known moments give exact results

- [ ] T044 [P] [US5] Tests in `tests/test_stopwatch.c`: result equals press moments, continue, laps, full list, reset only when stopped, app change, clock change
- [ ] T045 [US5] Implement the stopwatch in `core/src/app_stopwatch.c`, including `Stopwatch.state`, `Stopwatch.started`, `Stopwatch.collected` and `Stopwatch.laps` from data-model.md
- [ ] T046 [US5] Draw the stopwatch and laps in `ui/src/screen_stopwatch.c` and the running mark on Main in `ui/src/screen_main.c`, with approved pictures

**Checkpoint**: stopwatch works in the simulator

---

## Phase 8: User Story 6 - Button labels (P2)

**Goal**: every button job is named on the screen

**Independent Test**: labels and real button jobs agree on every screen and in every state

- [ ] T047 [P] [US6] Test in `tests/test_labels.c` that visits every screen and state: a button has a label exactly when it has a job, and every word fits
- [ ] T048 [US6] Give each app its labels in `core/src/labels.c`, with the mark for hold jobs
- [ ] T049 [US6] Draw labels at the positions from `sim/layout.h` in `ui/src/labels.c`

**Checkpoint**: the device can be used without instructions

---

## Phase 9: User Story 7 - Top bar (P2)

**Goal**: time, date, battery level and wireless status on every screen except Main

**Independent Test**: the bar is present and correct on every screen except Main

- [ ] T050 [P] [US7] Tests in `tests/test_topbar.c`: present on every screen except Main, minute change during the stopwatch, unset clock, low battery, `Status.wifi_on` and `Status.bluetooth_on` from data-model.md, and minute updates with a longer `DeviceSettings.update_interval`
- [ ] T051 [US7] Provide the bar's values for all apps in `core/src/topbar.c`
- [ ] T052 [US7] Draw the bar in `ui/src/topbar.c`, and the battery and wireless symbols on Main in `ui/src/screen_main.c`, with approved pictures
- [ ] T053 [US7] Add the wireless keys (W, L) in `sim/main.c`

**Checkpoint**: all screens are complete in the simulator. **Maintainer tries the simulator here.**

---

## Phase 10: Board basics and measurements

**Purpose**: test the hardware assumptions before relying on them. Needs the board with the two added buttons.

- [ ] T054 Create `boards/waveshare_s3_epaper_154_v2/` with `board.cmake`, `pins.h`, `layout.h`, `sdkconfig.defaults` and `partitions.csv`, and board selection in the root `CMakeLists.txt`
- [ ] T055 Write the button test program in `tools/button_test/`, showing each press over USB; maintainer confirms all four buttons
- [ ] T056 [P] Write the clock chip driver in `drivers/pcf85063/`: time, time lost, alarm, interrupt
- [ ] T057 [P] Write the climate sensor driver in `drivers/shtc3/`, with its checksum
- [ ] T058 [P] Write the e-paper driver in `drivers/ssd1681/`: full and partial update, and partial update after power off
- [ ] T059 [P] Write the codec driver in `drivers/es8311/`, and calculated tones
- [ ] T060 Measure S1–S5 from research.md with a small program in `tools/spikes/`; record results in `specs/001-daily-clock/hardware-checks.md` and change the plan where an assumption fails

**Checkpoint**: all five assumptions are confirmed, or the plan is changed

---

## Phase 11: User Story 8 - Carry it for days (P3), and the device program

**Goal**: everything from the simulator runs on the board, sleeping between events

**Independent Test**: hardware checks in quickstart.md

- [ ] T061 [P] [US8] Tests in `tests/test_power.c`: all three values of `DeviceSettings.update_interval`, "as of" with `Status.drawn_at` from data-model.md, sleep depth, next wake-up, power-off confirmation with and without running timers
- [ ] T062 [US8] Implement update interval, sleep depth and power off in `core/src/power.c`
- [ ] T063 [US8] Connect the drivers to the interfaces in `boards/waveshare_s3_epaper_154_v2/board.c`, including battery percent
- [ ] T064 [US8] Write the three tasks in `main/app_main.c`, `main/display_task.c` and `main/sound_task.c`, with press moments taken in the interrupt
- [ ] T065 [US8] Implement stored records with NVS in `main/storage.c`
- [ ] T066 [US8] Implement deep and light sleep, retained state and picture, wake-up by press, and the backup wake-up in `main/sleep.c`
- [ ] T067 [US8] Correct stopwatch results with the clock chip in `main/press_time.c`
- [ ] T068 [US8] Switch off and on with the battery-hold pin in `boards/waveshare_s3_epaper_154_v2/board.c`

**Checkpoint**: the device runs on its battery

---

## Phase 12: Finish

- [ ] T069 [P] Write `README.md`: purpose, wiring of the two buttons, build steps, adding a board, licences
- [ ] T070 [P] Add the device build to `.github/workflows/ci.yml`
- [ ] T071 Do all hardware checks from quickstart.md and record them in `specs/001-daily-clock/hardware-checks.md`
- [ ] T072 Correct what the checks find, adding a test in `tests/` for each fault that can be tested on a PC
- [ ] T073 Maintainer uses the device for 7 days (SC-002, SC-005, SC-008) and approves it in `specs/001-daily-clock/hardware-checks.md`; only then does 002 start

---

## Dependencies & Execution Order

- Phase 1 → Phase 2 → US1 → US2 → US3. US2 needs Main to show its result; US3 needs the settings screen.
- US4 needs the alert path from US3. US5 needs only Phase 2 and US1.
- US6 and US7 come after US1–US5, because their tests visit every screen.
- Phase 10 needs only Phase 1 and the wired board, so it can run beside Phases 3–9.
- US8 needs US1–US7 and Phase 10. Finish needs everything.

### Parallel examples

- Phase 2: T009, T011, T013 and T016
- US1: T019 and T022. US2: T026 and T027. US3: T033 and T034
- Phase 10: T056, T057, T058 and T059

## Implementation Strategy

1. **First result**: Phases 1–3, the main screen in the simulator.
2. **Useful clock**: US2 and US3, in the simulator.
3. **Complete in the simulator**: US4–US7. The maintainer tries it and asks for changes while they are cheap.
4. **On the board**: Phase 10, then US8 and Finish.

Commit after each task or small group of tasks.
