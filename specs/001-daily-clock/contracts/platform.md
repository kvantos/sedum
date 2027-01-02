# Contract: Platform and Boards

What a board must provide. The device and the simulator both implement it.

| Interface | Operations | If the part is absent |
|-----------|------------|-----------------------|
| display | show picture (partial or full), size | required |
| clock | read UTC and "time lost", set UTC, set wake-up moment | required |
| buttons | pressed/released with exact moment; pressed buttons at wake-up | required |
| storage | read and write a record | required |
| climate | measure | reported as absent, shown as `--` |
| battery | measure percent | reported as absent, symbol hidden |
| sound | play pattern, stop | alerts are shown only |
| radio | Wi-Fi and Bluetooth state | reported as off |
| power | sleep with wake-up moment, switch off | may do nothing |

## A board folder

`boards/<name>/` contains:

- `board.cmake`: chip type and the list of drivers used
- `pins.h`: pin numbers
- `layout.h`: the corner of the screen for each button's label
- `board.c`: connects the drivers to the interfaces above
- `sdkconfig.defaults` and `partitions.csv`

Chosen with `idf.py -DBOARD=<name> build`. An unknown name stops the build and lists the known boards.

## Rules

- Drivers receive pins and bus handles from the board and contain none themselves.
- The runner in `platform/src/runner.c` connects the interfaces with the core. Device and simulator share it, and the
  alert sounds in `platform/src/tone.c`.
- Switching off leaves an empty screen, because e-paper would keep showing a stopped clock.
- A failing optional part is reported as absent. It never stops the device.
- `core/` and `ui/` never ask which board they run on.
