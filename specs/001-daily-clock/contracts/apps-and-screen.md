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
| Fri, Jan 1, 14:35 WB 85% |        |NEXT      WB 85%     TURN |
+--------------------------+ 18     |       14:35         moon |
|NEXT                 START|        |   Fri, January 1, 2027   |
|                          | 36     |   Berlin DST OFF         |
|        app content       |        |   Tokyo  22:35           |
|                          |        |   21.5°C    45%          |
|                          | 182    |   Alarm  Sat 07:00  marks|
|EDIT                   LAP|        |REFRESH              INFO |
+--------------------------+ 200    +--------------------------+ 200
```

The other faces of Main keep the labels and use the middle for a dial. In the corners beside it are the next alarm, the
moon, daylight saving time, and the marks.

The picture can be turned by quarters. Buttons do not move, so the labels change corners. On Main, battery and radios
stand between the two upper labels, or between the lower ones if there is more room.

- Labels stand at the edge beside their button, at the place set in the board's `layout.h`. The drawing shows the
  first layout: FUNCT and SET on the left, + and − on the right.
- `W` and `B` stand for the Wi-Fi and Bluetooth symbols, shown only while that radio is on.
- A hold job is written with a dot before the word, such as `•RESET`.
- Updates are partial, except for REFRESH, the first drawing, and every 30th update.
