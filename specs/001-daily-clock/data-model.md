# Data Model: Daily Clock

All state is one plain structure without pointers, so that it can be copied into memory that survives deep sleep.

**Time types**

- `utc`: whole seconds since 1970-01-01 UTC, from the clock chip.
- `steady`: milliseconds on a time line that is never corrected (research R5). Used for timers and the stopwatch.

## ClockSettings (stored)

| Field | Rule | Start value |
|-------|------|-------------|
| `home_zone`, `second_zone` | a place in the built-in table | UTC |
| `home_dst`, `second_dst` | AUTO, ON, OFF; always AUTO in this feature | AUTO |
| `hour_format` | 24 or 12 | 24 |
| `date_format` | month by name, YYYY-MM-DD, DD.MM.YYYY, DD/MM/YYYY, MM/DD/YYYY | month by name |
| `temperature_unit` | C or F | C |
| `week_start` | Monday or Sunday | Monday |
| `language` | en, ru, fr, es, de | en |
| `face` | digital, hands 12 h, hands 24 h, one hand 12 h, one hand 24 h | digital |

Zones are stored by name, not position, so that a new table in an update cannot change the user's choice.

## DeviceSettings (stored)

| Field | Rule | Start value |
|-------|------|-------------|
| `volume` | 0–10; 0 is muted | 6 |
| `update_interval` | 1 minute, 5 minutes, MANUAL | 1 minute |
| `turned` | quarter turns of the picture, clockwise, 0–3 | 0 |
| `snooze_minutes` | 1–30 | 10 |

## Zone (built in)

`region`, `place`, `standard_offset`, optional `dst_rule` (start, end, offset), optional `extra_dates` (moment and
offset) that take priority over the rule.

## Alarm (stored, 0 to 10 in the list)

| Field | Rule |
|-------|------|
| `hour`, `minute` | 0–23, 0–59, home time |
| `enabled` | on or off |
| `repeat` | ONCE, DAILY, WEEKDAYS, DATE, MONTHLY |
| `weekdays` | for WEEKDAYS: at least one of seven |
| `date` | for DATE: a real calendar day; date and time not in the past when saved |
| `month_day` | for MONTHLY: 1–31; in shorter months the last day is used |

- **Next ring** is calculated from the rule, never stored. A time skipped by a DST change rings at the moment of the
  change. A repeated time rings the first time only.
- **After ringing**: ONCE and DATE set `enabled` to off.
- An alarm is due when its next ring, calculated from the last check, is now or earlier. Setting the clock moves the
  last check to the new time, so skipped alarms do not ring.

## Timer (3; defaults and running state stored)

| Field | Rule | Start value |
|-------|------|-------------|
| `default_length` | 1 s to 99:59:59 | 1, 5, 10 min |
| `length` | 1 s to 99:59:59 | `default_length` |
| `state` | READY, RUNNING, PAUSED | READY |
| `end` | `steady`; only when RUNNING | – |
| `remaining` | milliseconds; only when PAUSED | – |

READY → START → RUNNING → PAUSE → PAUSED → START → RUNNING. RUNNING → end reached → alert, READY.
RESET from any state → READY with `length` = `default_length`.

## Stopwatch (not stored)

| Field | Rule |
|-------|------|
| `state` | ZERO, RUNNING, STOPPED |
| `started` | `steady` moment of the press that started it |
| `collected` | milliseconds from earlier runs |
| `laps` | up to 20 total times; when full, LAP only shows FULL |

ZERO → START → RUNNING → STOP → STOPPED → START → RUNNING. RESET only from STOPPED → ZERO.

## Alert (up to 13: 10 alarms and 3 timers)

| Field | Rule |
|-------|------|
| `source` | alarm position or timer number |
| `due` | `steady` moment |
| `state` | WAITING, RINGING, SNOOZED, MISSED |
| `auto_snoozes` | 0–3 |

- One alert rings at a time; others that are due wait their turn.
- RINGING → SET → removed. RINGING → other button → SNOOZED until now + `snooze_minutes`.
- RINGING for 60 s without a press → SNOOZED, `auto_snoozes` + 1. When it is already 3 → MISSED.
- MISSED is cleared by the next button press.
- Changing or deleting an alarm, or resetting a timer, removes its alert.

## Status (not stored)

| Field | Rule |
|-------|------|
| `temperature`, `humidity` | value or absent |
| `battery_percent` | 0–100 or absent; low at 15 or less |
| `wifi_on`, `bluetooth_on` | always off on the device in this feature; can be switched in the simulator |
| `clock_known` | false when the clock chip lost its time |
| `drawn_at` | `utc` of the last Main drawing, for "as of" |

## Screen state

`app` (MAIN, ALARMS, TIMERS, STOPWATCH), `mode` (VIEW, EDIT, SETTINGS, CONFIRM, ALERT), selected row, edited field
with its unsaved value, and last press. An alert keeps the previous screen state and returns to it. Leaving EDIT or
SETTINGS with BACK, or after 2 minutes without a press, drops the unsaved value.
