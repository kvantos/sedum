# Sedum Constitution

## Core Principles

### I. Hardware-Free Core

- `core/` holds all logic for time, timezones, alarms, timers and the stopwatch, as plain C. It MUST NOT
  include ESP-IDF, FreeRTOS, LVGL, SDL or driver headers.
- `core/` and `ui/` MUST reach the outside world only through small interfaces: display, clock, climate
  sensor, sound, buttons, power, and storage.
- The core MUST NOT read the time by itself. The current time is always passed in or comes from the clock
  interface, so any moment can be tested.
- Every screen MUST work in the desktop simulator before, or together with, the device.

Rationale: most of the product can be built and checked on a PC, without flashing a board.

### II. Board Code Kept Separate

- Everything specific to one board (pins, chip type, memory settings, list of drivers, button and label
  positions) MUST live in `boards/<name>/`.
- A driver in `drivers/` serves one chip and MUST NOT contain pin numbers or board names.
- `core/` and `ui/` MUST NOT contain board-specific conditions.
- A part that a board lacks MUST be reported as absent, and its value is shown as `--`. It is never an error.
- The simulator is built as a second board and MUST stay working.

Rationale: the same firmware must be able to move to other ESP32 boards.

### III. Every Behavior Has a Test

- Each acceptance scenario that can run without hardware MUST have an automated test on the PC, added in
  the same change as the behavior.
- Tests MUST be deterministic: simulated time, no real waiting, no network.
- Calendar logic MUST be tested at its edges: DST changes in both directions, month ends, leap years and
  year ends.
- Behavior that needs hardware (sleep, wake-up, sound, e-paper, sensor) MUST be checked on the real board
  with written steps and recorded results. "Works in the simulator" MUST NOT be reported as "works on the
  device".

Rationale: a missed alarm is the worst failure this device can have.

### IV. Time Is Exact

- Durations MUST be calculated from fixed start or end moments, never by adding up ticks.
- Stopwatch times MUST come from the moment of the button press, never from a screen update.
- Changing the clock, timezone or DST MUST NOT alter a running timer or stopwatch.
- The device MUST NOT show an old time as if it were the current one.

Rationale: the screen is slow and the chip sleeps, so neither can be the source of time.

### V. Low Power by Default

- The device MUST sleep whenever nothing needs the processor. Busy waiting and polling MUST NOT be used
  where a wake-up source exists.
- Each feature that adds a wake-up or keeps a part powered MUST state this in its plan.
- Battery claims MUST come from measurements on the board.

Rationale: an everyday-carry device that is often flat gets left at home.

### VI. Offline and Private

- Every feature MUST work without a phone, PC or network, except features whose purpose is the network.
- Network features MUST be off until the user turns them on, and the device MUST stay fully usable without
  them.
- No telemetry, accounts or third-party calls.

Rationale: the device must work on the trail.

### VII. Simplicity for One Maintainer

- Prefer the simplest design that meets the current spec. Added dependencies, tasks or layers MUST be
  justified in the feature's plan.
- Apps share one settings screen, one button model and one alert path. A new app MUST NOT add its own copy.
- Support for a further board is added only when it is wanted, not in advance.

Rationale: one person has to understand and maintain all of it.

## Technology and Platform Constraints

- Language: C (C17). Build: CMake, with ESP-IDF's tools for the device.
- Device framework: ESP-IDF v6.1.1 and the FreeRTOS kernel it includes. An external FreeRTOS kernel is
  not used.
- User interface: LVGL, in black and white. Simulator: SDL2.
- First board: Waveshare ESP32-S3-ePaper-1.54 V2 (200×200 e-paper), with two added buttons.
- Dependency versions MUST be pinned.
- License: Apache-2.0. Code adapted from other projects MUST keep its copyright and license notice. This
  applies to Box Breathing (MIT) when it is used.

## Development Workflow and Quality Gates

- Work follows Spec Kit: specify → clarify → plan → tasks → analyze → implement. One feature is one
  `specs/NNN-name/` directory and one git branch.
- Specs describe what the user gets and why. Technology choices belong in `plan.md`.
- The maintainer reviews each spec and each task list before implementation starts.
- A feature is complete only when its PC tests pass, the simulator and device builds succeed without
  warnings in project code, and its hardware checks are recorded on the real board.
- The next feature MUST NOT start before the current one works on the real board.
- Uncertain hardware assumptions MUST be tested on the board and recorded in `research.md` before work
  that depends on them.

## Governance

- This constitution takes precedence over other project practices. Every `plan.md` MUST contain a
  Constitution Check. Exceptions are allowed only when recorded and justified under Complexity Tracking.
- Amendments are made through `/speckit-constitution`, need the maintainer's approval, and carry a version
  change: MAJOR for removing or redefining a principle, MINOR for a new or expanded principle or section,
  PATCH for wording.
- Compliance is reviewed when the plan is written and again before a feature is called complete.

**Version**: 1.0.0 | **Ratified**: 2027-01-01 | **Last Amended**: 2027-01-01
