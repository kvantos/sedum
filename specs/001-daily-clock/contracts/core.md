# Contract: Core

The core has no threads, no waiting, no memory allocation and no access to hardware or the current time.

## Events (in)

Every event carries `at`: the clock chip's time in milliseconds at that moment. The core derives UTC and steady time
from it, so the two can never disagree.

| Event | Content |
|-------|---------|
| START | whether the clock time is known, and the reason: switched on, or unexpected restart. Stored records are loaded before |
| BUTTON | button, pressed or released |
| TIME | nothing; sent when a requested moment is reached |
| CLIMATE | temperature and humidity, or absent |
| BATTERY | percent, or absent |
| RADIO | Wi-Fi on/off, Bluetooth on/off |

Contact bounce is already removed. The core itself recognizes short press, hold (1 s), SET hold (3 s) and repeat.

- A button with no hold job acts when it is **pressed** (START, STOP, LAP). One with a hold job acts on **release**.

## Effects (out)

| Effect | Meaning |
|--------|---------|
| `redraw` | NONE, PARTIAL or FULL |
| `sound` | KEEP, STOP, or a pattern with volume |
| `save` | which records changed |
| `measure` | measure climate, battery, or both |
| `set_clock`, `clock_utc` | new time for the clock chip |
| `next_wake` | next moment needed, in the clock chip's milliseconds, or never |
| `sleep` | AWAKE, LIGHT or DEEP: the deepest sleep allowed until then |
| `power_off` | switch off now |

## Promises

1. The same state and event always give the same result.
2. `next_wake` is always set while an alarm, timer, snooze, repeat or screen update is pending.
3. Events may arrive late: everything that was due is handled, and nothing is lost.
4. Moving the clock changes no timer, stopwatch or snooze.
