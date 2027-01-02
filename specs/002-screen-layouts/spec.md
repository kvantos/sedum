# Feature Specification: Layout Files for Main

**Feature Branch**: `002-screen-layouts`

**Created**: 2027-01-01

**Status**: Draft

**Input**: User description: "Can we implement something like a framework, so main screen style will be described in
some language and then compiled into actual screens during compilation? Designing the main screen is a huge subject, so
having some framework to adjust it without shoveling source code maybe makes sense."

The person in this specification is the **designer**: whoever changes how Main looks. Today that is the maintainer. A
**face** is one look of Main, such as Digital or Hands 12 h. A **layout file** is the text that describes one face.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Change a face by editing text (Priority: P1)

The designer opens the layout file of a face, moves the date window, makes a hand longer or picks another font, builds
as usual, and sees the change. No source code is touched.

**Why this priority**: This is the purpose of the feature. Everything else makes it more comfortable.

**Independent Test**: Rebuild today's five faces as layout files and compare them with the approved pictures. Then
change one number in one file and check that only that part of that face has changed.

**Acceptance Scenarios**:

1. **Given** the five faces as layout files, **When** every scene of Main is drawn, **Then** each picture is the same as
   the approved one, dot for dot.
2. **Given** a layout file, **When** the designer changes the position of one element and builds, **Then** that element
   is drawn at the new position, and everything else stays as it was.
3. **Given** a layout file, **When** the designer removes an element, **Then** it is gone from that face and still
   present on the others.
4. **Given** a face with INFO, **When** its layout file says which elements are shown with and without INFO, **Then**
   pressing − switches between the two.

---

### User Story 2 - Mistakes are found before they reach the device (Priority: P1)

The designer mistypes a name or places a text partly outside the screen. The build stops and says what is wrong and
where, in words that do not require knowing the source code.

**Why this priority**: A wrong layout must never end up as a blank or cut-off clock in someone's pocket.

**Independent Test**: Build a set of layout files with one mistake each, and compare each message with the expected one.

**Acceptance Scenarios**:

1. **Given** an unknown element, value, font or property, **When** the designer builds, **Then** the build stops and the
   message names the file, the line and the unknown word, and lists the words that are possible there.
2. **Given** a text that leaves the screen or overlaps another text in any of the five languages, **When** the tests
   run, **Then** they fail and name the face, the language, the text and the value that caused it.
3. **Given** several mistakes in one file, **When** the designer builds, **Then** all of them are listed at once.
4. **Given** a file without mistakes, **When** the designer builds, **Then** the build adds no messages.

---

### User Story 3 - See a change at once (Priority: P2)

The designer keeps the simulator open beside the editor. Each time the layout file is saved, the simulator shows the
new look, with the same time, alarms and settings as before.

**Why this priority**: Design means trying many small changes. Without this, each one needs a build and a restart.

**Independent Test**: With the simulator open, change a number in a layout file, save it, and watch the window.

**Acceptance Scenarios**:

1. **Given** the simulator is running, **When** the designer saves a changed layout file, **Then** the face is redrawn
   with the change, without a restart.
2. **Given** the simulator is running, **When** the saved file has a mistake, **Then** the last good look stays, and the
   message from User Story 2 is printed in the terminal.
3. **Given** the designer wants to see rare states, **When** they use the simulator's keys, **Then** they can move the
   time, and change battery, radio and language, as before.

---

### User Story 4 - Add a face of one's own (Priority: P3)

The designer copies a layout file, gives the face a name, and finds it in Main's settings under Clock face.

**Why this priority**: It follows from the first story, but changing the existing faces is useful without it.

**Independent Test**: Copy a layout file under a new name, build, and choose the new face in the settings.

**Acceptance Scenarios**:

1. **Given** a new layout file with a name, **When** the project is built, **Then** the face is offered in Main's
   settings after the existing ones.
2. **Given** the new name has no translation yet, **When** another language is chosen, **Then** the English name is
   shown.
3. **Given** the user has chosen a face, **When** faces are added or reordered in a later version, **Then** the same
   face is still chosen.
4. **Given** the chosen face no longer exists, **When** the device starts, **Then** Main is digital.

### Edge Cases

- **Clock not set**: hands cannot show an unknown time, so Main is digital with its message, whatever face is chosen.
- **Value that is absent**, such as the temperature without a sensor or the next alarm when none is set: the layout file
  can say what to show instead. Otherwise the element is left out, or shows `--` for a measured value.
- **Text longer than its place** in one language: the layout file can offer a smaller font or a second line. If nothing
  fits, the tests fail.
- **Elements on top of each other**: they are drawn in the order of the file. Hands may cover texts on purpose, but two
  texts may not overlap.
- **Turned picture**: a layout is always described upright. The button labels follow the buttons by themselves.
- **Two faces with the same name**: the build stops.
- **A file without any elements**: the build stops.

## Requirements *(mandatory)*

### Functional Requirements

**Describing a face**

- **FR-001**: Each face of Main MUST be described by exactly one text file, which can be changed with any text editor.
- **FR-002**: A layout file MUST be able to contain every kind of element that Main shows today: text, symbol, line,
  box with square or round corners, dial with ticks and numbers, hand, small dial, moon with its days, next alarm, and
  the marks for timers, stopwatch, mute and missed alerts.
- **FR-003**: A layout file MUST be able to use every value that Main shows today, by a readable name.
- **FR-004**: Position, size, alignment and font MUST be adjustable wherever they make sense, as well as the length and
  width of hands, and the length, width and spacing of ticks.
- **FR-005**: An element MUST be able to depend on a condition that Main knows: INFO is shown, an alarm is set or
  snoozed, daylight saving time is on, or a value is absent.
- **FR-006**: Layout files MUST allow comments.
- **FR-007**: Faces MUST be able to share parts, so that a change to something they have in common is made once.
- **FR-008**: A layout file MUST NOT decide what a button does. Button labels MUST be placed beside the buttons as
  before and MUST NOT be part of a layout file.

**Checking**

- **FR-009**: The build MUST stop on an unknown word, a missing or impossible value, a duplicate face name, or an
  element whose fixed size leaves the screen.
- **FR-010**: Each message MUST name the file, the line and the problem, and list the allowed words if a word is
  unknown.
- **FR-011**: The tests MUST draw every face in every language with its longest texts, and fail if a text is cut off,
  overlaps another text or contains a character that the font lacks. A new face MUST be included without changing a
  test.

**Trying out**

- **FR-012**: The simulator MUST show a saved change without a build or a restart, and keep its time and settings.
- **FR-013**: The simulator and the device MUST draw the same picture from the same file and the same values.
- **FR-014**: After a mistake in a saved file, the simulator MUST keep the last good look and print the message.

**On the device**

- **FR-015**: The five faces of feature 001 MUST look the same as before.
- **FR-016**: The device MUST NOT read layout files. They become part of the firmware during the build.
- **FR-017**: The chosen face MUST be stored so that adding, removing or reordering faces does not change the choice.
- **FR-018**: A device updated from feature 001 MUST keep the face that was chosen there.
- **FR-019**: The words of the layout files MUST be described in one document with an example of each element.

### Key Entities

- **Face**: a name shown in the settings, a lasting identity for storing the choice, and an ordered list of elements.
- **Element**: one thing that is drawn: its kind, its place and size, the value it shows, and the condition under which
  it is shown.
- **Value**: something Main knows, such as the time, the date in the second timezone, or the day of the moon. Values are
  already formatted and translated.
- **Shared part**: a group of elements that several faces use.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All approved pictures of Main from feature 001 are reproduced without a single different dot.
- **SC-002**: Moving an element, changing a font and lengthening a hand each need a change in one file and none in the
  source code.
- **SC-003**: The simulator shows a saved change within 1 second.
- **SC-004**: For each kind of mistake in FR-009, the message alone is enough to find the line.
- **SC-005**: The maintainer, using only the document from FR-019, makes a new face from a copy in under 30 minutes.
- **SC-006**: On the real board, drawing a face takes no more than 20 ms longer than in feature 001, and the device uses
  no additional power between updates.

## Assumptions

- **Designer**: able to edit a text file and run the build command. Programming is not needed.
- **Only Main**: the other screens share one list and one editor, which already keep them uniform.
- **Order of work**: the constitution says that the next feature starts only after the current one works on the real
  board. The maintainer made an exception for writing this specification, because it needs only the simulator. An
  exception for building it has to be decided and recorded in the plan.
- **Numbering**: this feature takes number 002. Pomodoro and breathing follow as 003 and 004.
- **Base**: the faces as they are at the end of feature 001, including changes made while it is being reviewed.
- **Values** are limited to what Main knows today. A new value or a new kind of element still needs programming.

### Out of Scope

- Changing or loading a layout on the device, by cable or by radio.
- A graphical editor.
- Layout files for other screens, including the calendar.
- Animations, gray tones and pictures from image files.
- Other screen sizes.
