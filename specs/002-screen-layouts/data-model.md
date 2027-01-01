# Data Model: Layout Files for Main

## Face

| Field | Rule |
|-------|------|
| `number` | 0 to 255, unique, never reused; stored as `ClockSettings.face` |
| `name` | English text shown in the settings, unique, translated through `po/` |
| elements | at least one, drawn in this order |

An unknown stored number is shown as face 0.

## Element

Every element has a kind, a place, its own properties, and `when`: conditions that must all hold. The words and
properties are in [`ui/faces/README.md`](../../ui/faces/README.md).

| Condition | Holds |
|-----------|-------|
| `clock` | the time is known |
| `info` | INFO is shown |
| `alarm` | an alarm will ring |
| `snoozed` | the next alarm is a snoozed one |
| `dst` | daylight saving time at home |

`not` before a word turns it around.

## Shared part

A file in `ui/faces/parts/` with elements only. `[[use]]` puts them in place. A part cannot use another part.

## Value

A named text of Main, already formatted and translated. An empty value and the space before it are left out.
