# Quickstart: Checking Layout Files

## Build and test

```sh
cmake -S tests -B build-tests -G Ninja && cmake --build build-tests && ctest --test-dir build-tests -j4
cmake -S sim -B build-sim -G Ninja && cmake --build build-sim
```

Expected: all tests pass, among them the approved pictures of every face (SC-001).

## By hand in the simulator

1. Start `build-sim/sedum-sim` and choose *Hands, 12 h*.
2. In `ui/faces/hands_12.toml`, change `length` of a hand and save. The hand changes within a second; time and alarms
   stay (SC-003).
3. Write `lenght` instead. The terminal names file and line, and the face stays as it was.
4. Correct it, and the face is loaded again.

## A face of one's own (SC-005)

1. Copy `ui/faces/one_hand_24.toml`, and give it another `number` and `name`.
2. Build. The face is in Main's settings under Clock face.

## On the board

| Check | Expected |
|-------|----------|
| Time for drawing each face, compared with feature 001 | at most 20 ms more (SC-006) |
| Each face beside its picture from the simulator | the same |
| Current between updates | as in feature 001 |
