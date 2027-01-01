# Quickstart and Validation: Daily Clock

## Get the code

```bash
git clone --recursive git@github.com:kvantos/sedum.git     # or, in an existing copy:
git submodule update --init --depth 1
```

## Workstation: tests and simulator (no ESP-IDF)

```bash
sudo pacman -S --needed git gcc cmake ninja python sdl2-compat
cmake -S tests -B build-tests -G Ninja && cmake --build build-tests && ctest --test-dir build-tests -j
cmake -S sim -B build-sim -G Ninja && cmake --build build-sim && ./build-sim/sedum-sim
```

| Key | Action |
|-----|--------|
| F, Up, Down, S | FUNCT, +, −, SET (hold the key to hold the button) |
| T | simulated time: normal, 60× or 3600× |
| J | jump to 5 seconds before the next alarm or timer |
| C, B, W, L | sensor on/off, battery level, Wi-Fi symbol, Bluetooth symbol |
| R | restart the device, keeping stored data |

## Device

```bash
get_idf
idf.py -DBOARD=waveshare_s3_epaper_154_v2 build
idf.py -p /dev/ttyACM0 flash monitor
```

The port may have another number. If the device is asleep and does not appear, hold BOOT while plugging in USB.

**Before connecting the 1000 mAh battery**: check its plug with a multimeter. According to the schematic, pin 1 of
the battery connector is plus and pin 2 is minus, and ready-made batteries often have them swapped. Use a battery
with a protection circuit. The board charges at about 0.2 A, so a full charge takes more than 5 hours.

## Checks on a PC

1. All tests pass.
2. In the simulator, set time, date and both timezones using only the four keys (SC-006).
3. Choose each of the five languages and look for cut-off or untranslated text (SC-010).
4. Visit every screen: each has the top bar except Main, and every label matches what its button does.
5. Add one alarm of each repeat type and press J for each: all ring.
6. Start three timers and the stopwatch, change the clock, and check that none of them jumps.

## Checks on the board (results go to `hardware-checks.md`)

| Check | Target |
|-------|--------|
| Button test program: all four buttons, short and held | every press seen once |
| Minute change on Main, 10 times, against the clock chip | within 5 s (SC-001) |
| Wake-up by each button and by the clock chip | press also does its job, answer within 1 s (SC-007) |
| 7 days with at least 4 alarms a day, overnight included | every alarm within 2 s (SC-002) |
| 1-hour timer against a reference | within 1 s (SC-003) |
| 10-minute stopwatch against a reference, three runs | within 0.1 s (SC-004) |
| Clock after 7 days | within 14 s (SC-005) |
| Average current at 1-minute updates | 2.5 mA or less, which is 14 days on 1000 mAh with reserve (SC-008) |
| Power off for an hour, then on with SET | time correct |
| Sensor failure, simulated by a test build | `--`, everything else works |
