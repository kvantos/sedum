# Research: Layout Files for Main

## R1. Smoother lines

- **Decision**: three rules borrowed from pixel art. They need whole numbers only.
  - *Same steps on both edges*: a line is drawn as rows of one constant width along its steeper direction. Before, each
    dot was judged by its own distance, so that the two edges stepped at different places.
  - *One eighth of the dial*: every angle is calculated between 0° and 45° and mirrored, so 5, 25, 35 and 55 minutes
    look alike.
  - *Round without bumps*: a circle of radius r contains the dots with x² + y² ≤ r² + r. Before, one dot stuck out on
    each side.
- **Taper**: a hand may become narrower toward its tip. This hides the steps best, and is one number in the layout file.
- **Limit**: the screen has only black and white at 184 dots per inch. Steps cannot disappear, only become regular.
- **Alternatives**: patterns of dots as gray (looks dirty at this size); real gray levels of the e-paper (several slow,
  flashing refreshes, so unsuitable every minute; could be tried on the board).

## R2. Format of the files

- **Decision**: TOML. It is easy to read, allows comments, and Python reads it without another package.
- **Line numbers**: `tomllib` does not report where a key stands. The generator finds the headers and keys with a second,
  simple pass. That pass also gives the order of elements of different kinds.
- **Alternatives**: YAML (needs a package, and indentation mistakes change the meaning); JSON (no comments); XML (hard to
  edit by hand); a language of our own (one more thing to learn).

## R3. From file to device

- **Decision**: constant C tables, written into the build folder. The device draws them with one interpreter.
- **Alternatives**: a C function per face (faster by a little, but the simulator could not reload it as simply, and
  faces would each need more flash); reading files on the device (needs a file system and a parser there).

## R4. Reloading in the simulator

- **Decision**: on a change the simulator runs the same generator, compiles the table with the same compiler into a small
  library and loads it. So there is only one way from file to picture (FR-013).
- **Consequence**: `face.h` does not include LVGL, and a table refers to fonts by number, which keeps compiling fast.
- **Alternatives**: a second reader for TOML in C (two readers can disagree).

## R5. Order and text

- **Decision**: a face is drawn straight into the picture, element by element, including its texts. LVGL draws text only
  after everything else is known, so it could not put a text above a dark disc. LVGL still draws all other screens.
- **Fonts** stay LVGL's format; their black-and-white dots are read directly.

## R6. Identity of a face

- **Decision**: each file has a `number`. It is stored, and it gives the order in the settings. The five present faces
  keep 0 to 4, which is what feature 001 stores (FR-018). Number 0 must exist, as it is shown when the clock is not set
  or a stored number is unknown.
- **Alternatives**: storing the file name (longer record, and renaming a file would lose the choice).
