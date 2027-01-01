# Contract: Apps and Screen

## An app provides

| Part | Content |
|------|---------|
| name | shown as the title |
| buttons | job for each button in its current state |
| labels | a word of up to 12 letters per button in every language, or none; a mark for a hold job |
| view | the values to show, already formatted and translated |
| settings | a list of fields: name, type, range, current value; may be empty |

Shared and never repeated in an app: top bar, button labels, settings and editing screen, alert screen, FUNCT
behavior, and the 2-minute return.

Later features add Pomodoro and breathing as further apps in the FUNCT order.

## Screen, 200×200

```text
All screens except Main              Main
+--------------------------+ 0      +--------------------------+ 0
| 14:35 Fri 01-01  WB  85% |        |NEXT                  85% |
+--------------------------+ 18     |          14:35           |
|NEXT                 START|        |     Fri 2027-01-01       |
|                          | 36     |   Berlin DST OFF         |
|        app content       |        |   Tokyo  22:35           |
|                          |        |   21.5°C    45%          |
|                          | 182    |   Alarm  Sat 07:00       |
|EDIT                   LAP|        |REFRESH        marks      |
+--------------------------+ 200    +--------------------------+ 200
```

- Labels stand at the edge beside their button, at the place set in the board's `layout.h`. The drawing shows the
  first layout: FUNCT and SET on the left, + and − on the right.
- `W` and `B` stand for the Wi-Fi and Bluetooth symbols, shown only while that radio is on.
- A hold job is written with a dot before the word, such as `•RESET`.
- Updates are partial, except for REFRESH, the first drawing, and every 30th update.
