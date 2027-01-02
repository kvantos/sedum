# Implementation Plan: Daily Clock

**Branch**: `001-daily-clock` | **Date**: 2027-01-01 | **Spec**: [spec.md](./spec.md)

## Summary

A pager-sized clock with alarms, three timers and a stopwatch, used through four buttons whose labels are on the
screen. All rules live in a hardware-free C core: an event goes in, the changed state and a list of effects come out.
The device (ESP32-S3 with e-paper) and a desktop simulator both run this core and the same screens. Between events the
device is in deep sleep, and its clock chip wakes it.

## Technical Context

**Language/Version**: C17; Python 3 for the generators of timezones, fonts and translations

**Languages on screen**: English, Russian, French, Spanish, German, from `.po` files

**Primary Dependencies**: ESP-IDF v6.1.1 with its FreeRTOS, LVGL v9.6.1, SDL2 (simulator), Unity v2.7.0 (tests)

**Storage**: ESP-IDF NVS on the device, files in the simulator

**Testing**: Unity with CTest on the PC, approved pictures for screens, written hardware checks on the board

**Target Platform**: Waveshare ESP32-S3-ePaper-1.54 V2 with two added buttons; Linux for the simulator

**Project Type**: embedded firmware with a desktop simulator

**Performance Goals**: answer to a press within 1 s from sleep; alarm within 2 s; stopwatch within 0.1 s in 10 min

**Constraints**: average current of 2.5 mA or less at 1-minute updates; state fits the 16 KB of memory kept during
deep sleep; no network

**Scale/Scope**: 4 apps, 10 alarms, 3 timers, 418 timezones, 200×200 black and white

## Constitution Check

| Principle | How the design meets it | Result |
|-----------|-------------------------|--------|
| I. Hardware-free core | Time is part of each event; `core/` has no outside headers, checked by building it alone for the tests | Pass |
| II. Separate board code | Pins, drivers and label positions only in `boards/`; the simulator is the second board | Pass |
| III. Tests | Tests are written before each behavior; hardware results go to `hardware-checks.md` | Pass |
| IV. Exact time | Steady time line, end moments instead of counting, press moment from the interrupt | Pass |
| V. Low power | Deep sleep by default; wake-ups are listed below | Pass |
| VI. Offline and private | No network code; wireless status is only an interface | Pass |
| VII. Simplicity | Three tasks, one event function, shared settings, alert, label and top-bar code | Pass |

**Wake-ups**: once per update interval on Main; at the next alarm, timer or snooze; each button press. The stopwatch
uses light sleep while running. While another app is on the screen, once a minute for the top bar, for at most 2
minutes unless the stopwatch is running.

Checked again after the design: no change, nothing for Complexity Tracking.

## Project Structure

### Documentation (this feature)

```text
specs/001-daily-clock/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/           # core, platform and boards, apps and screen
├── checklists/
└── hardware-checks.md   # results from the real board, added during implementation
```

### Source Code (repository root)

```text
CMakeLists.txt           # device build (ESP-IDF), selects boards/<BOARD>
core/                    # all rules; include/sedum/*.h and src/*.c
ui/                      # LVGL screens, fonts, shared top bar and labels
platform/                # interface headers only
drivers/                 # ssd1681, pcf85063, shtc3, es8311
boards/waveshare_s3_epaper_154_v2/
main/                    # device tasks, sleep, storage
sim/                     # desktop simulator
po/                      # translations, one .po file per language
tests/                   # core tests, screen pictures, timezone data
tools/                   # gen_tz.py, gen_font.py, gen_i18n.py, button_test/ (small device program)
third_party/             # lvgl and unity, downloaded by the build, not in Git
```

**Structure Decision**: `core/`, `ui/` and `platform/` are plain CMake libraries that are also ESP-IDF components, so
the device, simulator and tests build the same files.

## Order and Risks

1. Core, tests and simulator come first. They need no board.
2. The button test and the five SPIKE measurements in [research.md](./research.md) come before the device code that
   depends on them.

| Risk | What we do |
|------|------------|
| Partial update fails after the panel was switched off (S4) | Keep the panel powered in its own sleep mode |
| Deep sleep uses too much current (S1) | Find the part that stays on; check pin states first |
| Waking takes over 1 s (S1) | Shorten start-up; use light sleep for a short time after each press |
| Stopwatch misses its target (S3) | Keep the chip awake while it runs |
| Speaker too quiet in a pocket (S5) | Other tone; otherwise add a vibration motor (GPIO 43 or 44 is free) |

## Complexity Tracking

No exceptions.
