# Faces of Main

Each `.toml` file in this folder is one face of Main. The build turns the files into tables in the firmware; the device
never reads them. Buttons and their labels, battery and radio symbols are not part of a face.

## Try a change

1. Start `build-sim/sedum-sim` and choose the face in Main's settings (hold SET).
2. Change a file and save it. The face changes within a second, and the terminal says `Faces loaded.`
3. After a mistake the last good face stays, and the terminal names the file, the line and what is possible there.
4. Run the tests. They draw every face in every language with its longest texts and fail if a text is cut off or covers
   another one:

   ```sh
   cmake -S tests -B build-tests -G Ninja && cmake --build build-tests && ctest --test-dir build-tests -j4
   ```

   After a change on purpose the approved pictures in `tests/screens` differ as well.
   `SEDUM_APPROVE=1 build-tests/test_screens` replaces them; `git diff --stat` then names the ones to look at.

## Make a new face

Copy a file, give it a new `number` and `name`, and build. It is then in Main's settings under *Clock face*.

```toml
number = 5          # 0 to 255, stored on the device: never change it later, and never use it for another face
name = "My face"    # shown in the settings; translated in po/ after tools/update_po.sh

[[text]]
text = "{time}"
at = [100, 70]
align = "center"
font = "digits 56"
```

Number 0 must exist. It is shown while the clock is not set, and if the chosen face no longer exists.

## Places

`at = [x, y]` counts dots from the upper left corner, 0 to 199 in both directions. The device turns the picture by
itself. Keep these free, as the labels of the buttons are there: y from 0 to 15 and from 184 to 199.

For texts, symbols and boxes y is the upper edge, and `align` says what x is: `"left"` edge, `"center"` or `"right"`
edge. For round things `at` is the centre.

Elements are drawn in the order of the file, later ones over earlier ones.

## Conditions

Every element can have `when`, with one condition or a list of which all must be true:

| Condition | True while |
|-----------|------------|
| `clock`   | the clock is set |
| `info`    | INFO is shown (button −) |
| `alarm`   | an alarm is set |
| `snoozed` | an alarm was snoozed |
| `dst`     | home has summer time |

With `not ` before it, a condition is turned around: `when = ["clock", "not info"]`.

## Values

In `text`, `left` and `right`, a name in braces is replaced. An empty value disappears together with the space before
it. Besides values, only digits and signs are possible, as other words could not be translated.

| Value | Example |
|-------|---------|
| `{time}` | 14:35 |
| `{am pm}` | PM; empty with 24 hours |
| `{dst}` | DST; empty in winter |
| `{date}` | Fri, January 1, 2027 |
| `{weekday}` | Fri |
| `{day}` | 1 |
| `{month and day}` | January 1 |
| `{home}` | Berlin |
| `{second place}` | Tokyo |
| `{second time}` | 22:35, with am or pm and summer time |
| `{second date}` | Jan 1 |
| `{second month and day}` | January 1 |
| `{temperature}` | 21.5°C |
| `{humidity}` | 45% |
| `{climate}` | 21C/45% |
| `{alarm}` | the next alarm in one line |
| `{alarm day}` | Sat |
| `{alarm time}` | 07:00 |
| `{moon day}` | 24 |
| `{as of}` | as of 14:35; only if Main is not drawn every minute |
| `{message}` | what to do while the clock is not set |

## Fonts

| Font | Height | Characters |
|------|--------|------------|
| `small` | 12 | all |
| `normal` | 14 | all |
| `bold` | 16 | all |
| `large` | 24 | all |
| `digits 32`, `digits 40`, `digits 56` | 32, 40, 56 | digits and signs of a time |

`font` can be a list of up to three, such as `["bold", "normal", "small"]`. The first in which the text fits into
`width` is used.

## Elements

Properties with a value behind "=" can be left out.

### text

`text`, `at`, `align = "left"`, `font = "normal"`, `width = 200` (for a list of fonts and for `wrap`),
`wrap = false` (breaks the text into lines), `step = 16`, `invert` (white on black while this condition is true).

Instead of y, `"next"` can be written: below the last text or row, at the distance of that one's `step`. An empty text
takes no room.

```toml
[[text]]
text = "{alarm time}"
at = [2, 18]
font = "small"
invert = "snoozed"
```

### row

A text at each end of a row: `left`, `right`, `at`, `width`, `font = "normal"`, `step = 16`.

```toml
[[row]]
left = "{second place}"
right = "{second date}, {second time}"
at = [2, "next"]
width = 196
font = ["normal", "small"]
```

### symbol

`name`, `at`, `align = "left"`. Names: `bell`, `crossed bell`, `timer`, `stopwatch`, `muted`, `missed`, `wifi`,
`bluetooth`.

```toml
[[symbol]]
name = "bell"
at = [100, 119]
align = "center"
when = "alarm"
```

### marks

Symbols of what is going on: timer, stopwatch, no sound, missed alarm. `at` is the place of the first one, `align` the
side from which they are lined up (`"left"` or `"right"`), and `per_row = 4` after how many a row above begins.

```toml
[[marks]]
at = [198, 171]
align = "right"
```

### line

`from`, `to`, `width = 1`, `color = "black"` (or `"white"`).

```toml
[[line]]
from = [20, 90]
to = [180, 90]
width = 2
```

### box

An outline with up to three texts in its middle: `at` (upper left corner), `align = "left"`
(with `"right"`, `at` is the upper right corner), `height`, `width` (without it, as wide as the texts need), `round = 0` (corners, up to 3), `texts`.
The `y` of a text counts from the upper edge of the box.

```toml
[[box]]
at = [150, 84]
align = "right"
height = 31
round = 3
texts = [
    { text = "{weekday}", font = "small", y = 2 },
    { text = "{day}", font = "bold", y = 14 },
]
```

### disc

A filled circle: `at`, `radius`, `color = "black"`.

```toml
[[disc]]
at = [100, 99]
radius = 5
```

### ticks

Marks around a dial: `at`, `count` (how many around the circle), `from` and `to` (distance from the centre),
`width = 1` (odd widths look best), `except` (leaves out every so many, where other ticks are), `color = "black"`.

```toml
[[ticks]]
at = [100, 99]
count = 60
except = 5
from = 77
to = 80
```

### numbers

Numbers around a dial: `at`, `radius`, `count = 12`, `step = 1` (2 makes 2, 4, 6...), `font = "small"`.

```toml
[[numbers]]
at = [100, 99]
radius = 61
font = "bold"
```

### hand

`shows` (`hour`, `minute`, `second hour`, `second minute`; the second ones are for the second timezone), `at`,
`hours = 12` (or 24, for once around in a day), `length`, `tail = 0` (behind the centre), `width`, `tip` (width at the
far end; without it, as `width`), `edge = 0` (a white line around it, by which the hand is wider in total),
`color = "black"`. `width`, `tip` and `edge` can end in .5.

```toml
[[hand]]
shows = "minute"
at = [100, 99]
length = 73
tail = 12
width = 5
tip = 2
edge = 1.5
when = "not info"
```

### zone_dial

Small dial with the hour of the second timezone, dark from 18:00 to 6:00 there: `at`, `radius`, `hours = 12` (or 24).

```toml
[[zone_dial]]
at = [62, 99]
radius = 17
```

### moon

The moon as it looks now, on the side of the earth where home is: `at`, `radius`.

```toml
[[moon]]
at = [181, 34]
radius = 12
```

### moon_days

30 dots around the moon, large ones for the days since new moon: `at`, `radius`.

```toml
[[moon_days]]
at = [181, 34]
radius = 16
```

### use

Everything from a file in `parts/`, for what several faces have in common: `part`. With `when`, for all of it. A part
has no number and no name, and cannot use another part.

```toml
[[use]]
part = "moon"
```
