# Research: Daily Clock

Facts marked **(board)** come from Waveshare's schematic and example code for the ESP32-S3-ePaper-1.54 with the
ESP32-S3-PICO-1-N8R8 chip. Items marked **SPIKE** are assumptions to be tested on the real board before work that
depends on them.

## R1. Framework and kernel

- **Decision**: ESP-IDF v6.1.1 with its own FreeRTOS kernel (V10.5.1), built for one core
  (`CONFIG_FREERTOS_UNICORE`).
- **Rationale**: installed and working with the chip's drivers. One core is enough, behaves like standard
  FreeRTOS, and uses less power.
- **Alternatives**: the separate FreeRTOS repository (no ESP32-S3 drivers, kernel submodule empty); Arduino (weaker
  control over sleep); both cores (no need).

## R2. Board pins (board)

| Function | GPIO | Notes |
|----------|------|-------|
| FUNCT (added) | 1 | header pin 1, pressed = low, internal pull-up |
| + (added) | 2 | header pin 3, pressed = low, internal pull-up |
| − (BOOT) | 0 | 10 kΩ pull-up on the board, pressed = low |
| SET (PWR) | 18 | 10 kΩ pull-up on the board, pressed = low |
| Battery hold | 17 | high keeps the device on from the battery, low switches it off |
| Battery voltage | 4 | half of the battery voltage |
| Clock chip interrupt | 5 | active low, needs the internal pull-up |
| E-paper power | 6 | low = on |
| E-paper BUSY / RST / DC / CS / SCK / MOSI | 8 / 9 / 10 / 11 / 12 / 13 | BUSY high = busy |
| I2C SDA / SCL | 47 / 48 | clock chip 0x51, sensor 0x70, codec 0x18 |
| Audio power | 42 | low = on |
| Amplifier enable | 46 | high = on |
| I2S MCLK / BCLK / LRCK / DOUT | 14 / 15 / 38 / 45 | DOUT goes to the codec |
| Green light | 3 | low = on; keep high |

GPIO 0, 1, 2, 5, 17 and 18 all belong to the group that works during deep sleep (0–21).

## R3. Application design

- **Decision**: the core is one plain data structure and one function: event in, changed state and a list of
  effects out. Effects are redraw, sound, save, measure, set clock, next wake-up, power off.
- **Rationale**: every rule can be tested on a PC with simulated time; the whole state can be copied into memory
  that survives deep sleep.
- **Alternatives**: a FreeRTOS task and software timer per app (hard to test, prevents deep sleep).

## R4. Tasks on the device

- **Decision**: three tasks. `app` owns the core and draws into a buffer, `display` sends the buffer to the
  e-paper, `sound` plays patterns. Button interrupts record the moment of the press and put it in a queue.
- **Rationale**: a 2-second full refresh must not delay a button press or the start of an alarm.

## R5. Timekeeping

- **Decision**: the PCF85063 clock chip keeps UTC and is the only long-term time source. Timers and the stopwatch
  use a second time line, "steady time": chip time minus the sum of all corrections the user has made.
- **Rationale**: setting the clock then cannot move a running timer, and steady time survives restarts. The
  ESP32-S3 has no 32 kHz crystal on this board (those pins are used for audio), so its own sleep clock is a
  temperature-dependent oscillator and too inaccurate.
- **Time lost**: the chip's oscillator-stop flag means that the time is unknown.

## R6. Sleep and waking

- **Decision**: after each event the core gives the next moment it needs. The device sets the clock chip's alarm
  (second, minute, hour, day) one second early, then goes into deep sleep. Wake-up sources are the clock chip and
  all four buttons (any low). The ESP32's own timer, set 5 seconds later, is a backup if the chip's signal is
  missed.
- **Waking press**: the wake-up status tells which button it was, so that press is handled like any other.
- **While the stopwatch runs**, or the next moment is under 3 seconds away: light sleep, so state stays in memory
  and a press is timed at once.
- **State**: the core state and the last picture (5,000 bytes) are kept in the 16 KB of memory that stays powered.
- **After an unexpected restart**: the retained state is used if its checksum is right, so snoozed alerts continue.
  Otherwise the stored records are used.
- **While connected to a PC by USB**: no deep sleep, so that flashing and logs work.
- **SPIKE S1**: current in deep sleep, and time from press to first visible change.
- **SPIKE S2**: waking by each of the four buttons and by the clock chip; GPIO 17 stays high during sleep.

## R7. Stopwatch accuracy

- **Decision**: the interrupt records the press on the ESP32's microsecond timer. The result is then corrected
  against the clock chip's seconds, whose crystal is accurate.
- **Rationale**: SC-004 allows 0.1 s in 10 minutes. The light-sleep oscillator alone may not reach that.
- **SPIKE S3**: compare 10-minute runs with a reference.

## R8. E-paper

- **Decision**: our own driver `drivers/ssd1681`, 200×200, 1 bit per pixel. Command sequence and waveform tables
  are checked against the panel's datasheet and Waveshare's example.
- **Partial update**: needs the previous picture in the controller. Since its power is off during sleep, the driver
  first sends the previous picture again from retained memory.
- **Full refresh**: on SET on Main, on the first start, and after 30 partial updates, to clear ghosting.
- **Licence**: Waveshare's example has no licence file for this driver, so it is used as a reference and not
  copied. Waveform tables are data needed to drive the panel; their source is named in a comment.
- **SPIKE S4**: partial update after the panel's power was off; the real update times; ghosting after 30 updates.

## R9. Drawing

- **Decision**: LVGL v9.6.1, 1-bit colour, used by both device and simulator.
- **How it gets here**: `cmake/deps.cmake` downloads the release, compares its SHA-256 with the one written there, and
  unpacks it into `third_party/`. Git submodules were the first choice, but this repository stores objects with
  SHA-256 and LVGL's uses SHA-1, which Git cannot combine.
- **Rationale**: layout, text handling and a PC window are ready to use.
- **Alternatives**: u8g2 or own drawing code (smaller, but layout, text handling and the PC window would be ours to
  write).

## R10. Sound

- **Decision**: our own small `drivers/es8311` for playback only, using ESP-IDF's I2S driver. Register setup is
  adapted from Espressif's es8311 component (Apache-2.0, notice kept). Tones are calculated, not stored.
- **Rationale**: Espressif's es8311 1.0.0 supports only ESP-IDF below 6.0; esp_codec_dev 2.0.0 also brings USB
  audio, which is not needed.
- **SPIKE S5**: is it loud enough from inside a pocket?

## R11. Clock chip, sensor and battery

- **Decision**: small own drivers for PCF85063 and SHTC3, each a few registers. The battery level comes from the
  measured voltage through a table, averaged over 8 readings.
- **Limit**: the voltage reads high while charging, and the board has no charging signal for the processor.

## R12. Timezones

- **Decision**: `tools/gen_tz.py` turns the public timezone database (2026f) into a C table: region, place, yearly
  rule, and extra dates where a yearly rule is not enough. The result is committed.
- **Checked**: of 418 places, 415 are exactly described by a yearly rule for 2027–2036. There are 88 different
  rules, 30 of them with daylight saving. Havana, Gaza and Hebron need extra dates.
- **Special cases** that must work: half-hour change (Lord Howe), two-hour change (Troll), rule times before 00:00
  or after 24:00 (Nuuk, Gaza), and a winter time defined as the exception (Dublin).
- **Alternatives**: the C library's own timezone functions (no extra dates, and different results on PC and
  device).

## R13. Storage

- **Decision**: ESP-IDF's NVS, one versioned record each for clock settings, device settings, alarms and timers,
  with a checksum. Written only after a change. The simulator uses one file per record.
- **Damaged or unknown record**: starting values are used for that record only, and the device says so once.

## R14. Tests

- **Decision**: Unity v2.7.0 (downloaded like LVGL) with CTest for the core. Screens are drawn without a window and compared
  with approved pictures. Tests run separately and in parallel.
- **Alternatives**: ESP-IDF's Linux target (experimental, not needed when the core has no ESP-IDF code); QEMU (does
  not emulate this board's I2C, SPI, I2S or buttons).

## R15. Memory and flash

- **Decision**: PSRAM is not used, because it adds sleep current and a 1-bit picture needs 5,000 bytes. Flash: 3 MB
  for the program, 64 KB for settings, 64 KB for crash reports; the rest stays free.

## R16. Fonts

- **Decision** (approved by the maintainer after comparing rendered 200×200 screens):
  - Victor Mono Bold, about 56 pixels, digits only: clock, timer and stopwatch
  - Terminus Bold 24: the value being edited, and the title of an alert
  - Terminus 14: normal text, labels, top bar. Terminus Bold 16: dates, laps, selected rows. Terminus 12: where
    space is tight, such as long place names
- **Rationale**: the screen has no grey. Terminus is drawn pixel by pixel for this case, and includes Cyrillic.
  Its largest size is 32 pixels, so the large digits come from Victor Mono, which is smooth at that size but uneven
  at 13–16 pixels.
- **How**: `tools/gen_font.py` converts Terminus (BDF files) and Victor Mono (TTF) into LVGL's format at 1 bit per
  pixel. The results are committed, so building needs no font tools.
- **Cyrillic**: Terminus draws д, в, и, й in a handwritten style. Its own variants `dv1` and `ij1` give the printed
  shapes, and are applied.
- **Licence**: both use the SIL Open Font License 1.1. Their licence files are included, and the converted fonts get
  names of our own, because "Terminus Font" is a reserved name.
- **Alternatives**: Latin Modern (thin strokes break up at 184 dpi), LVGL's own fonts (made for grey edges).

## R17. Translation

- **Decision**: gettext's `.po` files, one per language in `po/`. The code holds English text marked with `_()`,
  `xgettext` collects it into `po/sedum.pot`, and `tools/gen_i18n.py` turns the `.po` files into C tables during the
  build. The device never reads `.po` files.
- **Same word, different meaning**: gettext contexts, for example SET as a button and "set" as an action.
- **Missing or uncertain** ("fuzzy") entries are left out, so the English text appears.
- **Checked or not**: each file's header has `X-Checked-By`. Russian is checked by the maintainer. French, Spanish
  and German start as "nobody yet".
- **Place names**: from Unicode's CLDR data, which covers 399 of the 418 places. `tools/gen_tz.py` writes them to
  `core/src/city_names.c`. Its licence (Unicode-3.0) is included.
- **Width**: a test draws every screen in every language and fails if text is cut off.
- **Fonts**: Terminus includes all five languages.
- **Later, Chinese, Japanese and Korean**: Unifont 16 for normal text and Fusion Pixel 12 for tight places, with only
  the characters that the translations use. Both were compared in rendered screens.
- **Alternatives**: `.mo` files on the device (needs a file system and a gettext library); text numbers instead of
  English text in the code (harder to read and to translate).

## R18. Faces with hands

- **Decision**: LVGL places the texts, and `ui/src/dial.c` draws ticks, hands and moon into the finished picture. It uses
  whole numbers only, so the PC and the device give the same picture and the approved pictures stay valid for both.
- **Hands over text** get a white edge, because there is no grey to separate them.
- **Alternatives**: LVGL's own slanted lines (made for smooth edges in grey, and need its larger drawing part).

## R19. Moon

- **Decision**: the mean length of a lunar month, counted from a known new moon. It is at most about 14 hours off, which
  is less than one pixel of the symbol can show. A test compares it with nine eclipses from 2024 to 2028.
- **North or south**: `tools/gen_tz.py` takes the side of the equator from the timezone database.
- **Alternatives**: the full calculation (many more terms for no visible difference).
