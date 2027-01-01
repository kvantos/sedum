# Feature Specification: Daily Clock

**Feature Branch**: `001-daily-clock`

**Created**: 2027-01-01

**Status**: Draft

**Input**: User description: "An auxiliary everyday-carry device, something like a smart watch but the size of a
pager. Main screen with clock, temperature, humidity, date, daylight saving status, second timezone and alarm
status. A FUNCT button switches to alarm clock, timers and stopwatch. Four buttons whose jobs change with the
app, with printed labels at the screen edges. Each app has its own settings. Works without an internet
connection."

## Button Model

The device has four buttons on its side walls. This model applies to every story below.

| Button | Main | Alarms | Timers | Stopwatch | Editing and settings | Alert ringing |
|--------|------|--------|--------|-----------|----------------------|---------------|
| FUNCT | next app | next app | next app | next app | BACK | SNOOZE |
| FUNCT, held | – | Main | Main | Main | – | – |
| + | – | previous in list | START / PAUSE | START / STOP | increase | SNOOZE |
| − | – | next in list | NEXT timer | LAP (running) / older laps (stopped) | decrease | SNOOZE |
| −, held | – | – | RESET | RESET (stopped) | decrease quickly | – |
| SET | REFRESH | EDIT | EDIT | – | OK | STOP |
| SET, held 3 s | Main settings | Alarm settings | Timer settings | – | – | – |

In editing and settings, holding + increases quickly. "Held" means 1 second unless stated otherwise.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the time and conditions at a glance (Priority: P1)

The user takes the device out of a pocket and, without pressing anything, reads the time, date, temperature,
humidity, daylight saving status, the time in a second timezone, and the next alarm.

**Why this priority**: This is the reason to carry the device. Everything else builds on it.

**Independent Test**: Set a known time and two timezones, leave the device alone, and check every value on the
main screen as minutes pass.

**Acceptance Scenarios**:

1. **Given** the clock is set, **When** a minute passes with no button pressed, **Then** the screen shows the new
   time without any user action.
2. **Given** the second timezone is on a different calendar day, **When** the user looks at Main, **Then** the
   second time is shown with its place name and a mark for the next or previous day.
3. **Given** the home timezone is in daylight saving time, **When** the user looks at Main, **Then** the status
   reads DST ON; after the change back, it reads DST OFF without any user action.
4. **Given** at least one alarm is on, **When** the user looks at Main, **Then** the day and time of the next
   alarm are shown; with none on, the screen says that no alarm is set.
5. **Given** the main screen is showing, **When** the user presses SET, **Then** temperature and humidity are
   measured again and the whole screen is redrawn cleanly.
6. **Given** the temperature and humidity sensor does not answer, **When** the screen updates, **Then** those
   values show `--` and everything else works as normal.

---

### User Story 2 - Set the device using only its buttons (Priority: P1)

On the trail, with no phone, PC or network, the user corrects the time, changes the date, or picks another
timezone.

**Why this priority**: The clock is useless until it is set, and the user must be able to correct it anywhere.

**Independent Test**: Start with an unset device and, using only the four buttons, set time, date and both
timezones; then restart it and check that everything was kept.

**Acceptance Scenarios**:

1. **Given** the user is on Main, **When** SET is held for 3 seconds, **Then** Main's settings open.
2. **Given** a value is being edited, **When** the user presses + or −, **Then** it changes by one step; **When**
   the button is held, **Then** it changes quickly until released.
3. **Given** a changed value, **When** the user presses SET, **Then** it is saved and the next field is selected;
   **When** the user presses FUNCT instead, **Then** the change is dropped.
4. **Given** the user is choosing a timezone, **When** a region and then a place are picked, **Then** the local
   time and daylight saving status follow that place's rules, with no network.
5. **Given** the device has never been set or has lost the time, **When** it starts, **Then** Main says that the
   clock must be set and does not show an invented time.
6. **Given** settings were saved, **When** the device restarts, **Then** all of them are kept.
7. **Given** the user is in Alarms or Timers, **When** SET is held for 3 seconds, **Then** that app's own settings
   open, not Main's.

---

### User Story 3 - Be alerted by alarms (Priority: P1)

The user sets alarms for waking up, for certain weekdays, for one date, or for the 1st of each month, and trusts
the device to ring while it is asleep in a pocket.

**Why this priority**: A missed alarm is the worst failure the device can have.

**Independent Test**: Add one alarm of each repeat type, move the simulated clock to each moment, and check that
each rings exactly when it is due.

**Acceptance Scenarios**:

1. **Given** a new device, **When** the user opens Alarms, **Then** the list is empty and offers to add one.
2. **Given** fewer than 10 alarms, **When** the user adds one, **Then** they can choose its time and one repeat
   type: once, daily, chosen weekdays, one specific date, or monthly on a chosen day.
3. **Given** 10 alarms exist, **When** the user opens the list, **Then** adding is not offered and the screen says
   that the limit is reached.
4. **Given** an alarm is due, **When** the device is asleep or showing any other app, **Then** it wakes, sounds,
   and shows the alarm.
5. **Given** an alert is ringing, **When** the user presses SET, **Then** it stops; **When** the user presses any
   other button, **Then** it goes quiet and rings again after the snooze time.
6. **Given** a monthly alarm on the 31st, **When** the month has 30 days or fewer, **Then** it rings on the last
   day of that month.
7. **Given** a once or specific-date alarm has rung and been stopped, **When** the user opens the list, **Then**
   the alarm is still there, switched off.
8. **Given** an alarm in the list, **When** the user edits it, **Then** they can switch it on or off, change it, or
   delete it after confirming.

---

### User Story 4 - Run countdown timers (Priority: P2)

The user starts a timer for tea and another for laundry, then goes back to the main screen.

**Why this priority**: Often used, but the device is already useful without it.

**Independent Test**: Start three timers with different lengths, leave the Timers app, and check that each alert
comes at the right moment and names its timer.

**Acceptance Scenarios**:

1. **Given** three timers, **When** all are started, **Then** all three count down at the same time.
2. **Given** a running timer, **When** the user leaves Timers or the device sleeps, **Then** it keeps counting, and
   Main shows that a timer is running.
3. **Given** a running timer, **When** the user pauses and later starts it, **Then** it continues from the
   remaining time.
4. **Given** a timer reaches zero, **When** any screen is showing, **Then** the device alerts and shows which timer
   ended.
5. **Given** a running timer, **When** the user changes the clock or timezone, **Then** its remaining time does not
   change.
6. **Given** a timer that is not running, **When** the user presses SET, **Then** they can change its length for
   this use; the default length is changed in the Timers settings.

---

### User Story 5 - Measure time with a stopwatch (Priority: P2)

The user starts the stopwatch, takes laps, and reads the exact result after stopping.

**Why this priority**: Often used, but the device is already useful without it.

**Independent Test**: Time known intervals against a reference, with laps, and compare the results.

**Acceptance Scenarios**:

1. **Given** the stopwatch is at zero, **When** the user presses +, **Then** it starts, and the label next to +
   changes from START to STOP.
2. **Given** it is running, **When** the screen is showing, **Then** the time updates about once per second.
3. **Given** it is running, **When** the user presses +, **Then** it stops and shows the exact time of the press in
   hundredths of a second, even if the screen takes longer to draw.
4. **Given** it is running, **When** the user presses −, **Then** a lap is recorded and timing continues.
5. **Given** it is stopped, **When** the user presses + again, **Then** timing continues from the shown value;
   **When** − is held, **Then** time and laps are cleared.
6. **Given** it is running, **When** the user goes to another app and returns, **Then** it is still running and
   correct.

---

### User Story 6 - Know what each button does (Priority: P2)

The user never has to remember button jobs, because the screen names them.

**Why this priority**: Button jobs change between apps, so the device is hard to use without labels.

**Independent Test**: Visit every screen and state, and compare labels with what each button does.

**Acceptance Scenarios**:

1. **Given** any screen, **When** a button has a job there, **Then** a short word at the screen edge beside that
   button names it; **When** it has no job, **Then** there is no label.
2. **Given** a button's job changes, such as START to STOP, **When** the screen updates, **Then** the label changes
   with it.
3. **Given** a button has a different job when held, **When** the label is shown, **Then** the hold job is marked
   as such.

---

### User Story 7 - Carry it for days (Priority: P3)

The user carries the device for days between charges, knows when the battery is low, and can switch it off for
storage.

**Why this priority**: Needed for everyday carry, but only after the functions work.

**Independent Test**: Measure battery life on the real board with each update interval, then switch off and on
again with the buttons.

**Acceptance Scenarios**:

1. **Given** the update interval is 1 minute, 5 minutes or manual only, **When** it is changed, **Then** Main
   follows it; with the last two, the screen shows "as of" and the time it was drawn.
2. **Given** the device is asleep, **When** any button is pressed, **Then** it wakes and that same press does its
   job.
3. **Given** the battery is low, **When** Main updates, **Then** a low-battery mark is shown.
4. **Given** Power off is chosen in Main's settings, **When** the user confirms, **Then** the device says that
   alarms will not ring while it is off, and switches off.
5. **Given** the device is off with its battery connected, **When** the user switches it on with SET, **Then** the
   time is correct.

### Edge Cases

- **Alarm in the skipped hour** (clocks go forward): it rings at the moment the clocks change.
- **Alarm in the repeated hour** (clocks go back): it rings once, the first time.
- **Clock moved forward past an alarm**: the skipped alarm does not ring; its next time is calculated again.
- **Clock moved back**: an alarm that already rang may ring again when its time comes again.
- **Home timezone changed**: alarms keep their local time, so a 07:00 alarm rings at 07:00 in the new place.
- **Two alerts at the same moment**: both are shown, one after the other; neither is lost.
- **Alert during editing**: the alert takes over the screen; afterwards, editing continues where it was.
- **Nobody answers an alert**: it rings for 1 minute, snoozes by itself up to 3 times, then stops. Main shows that
  it was missed until the next button press.
- **Specific date in the past**: it cannot be saved.
- **29 February**: a specific-date alarm accepts it only in leap years.
- **No button pressed during editing**: after 2 minutes, the change is dropped and the app's screen returns.
- **Sound volume at zero**: Main shows a mute mark; alerts still take over the screen.
- **Device restarts by itself**: alarms, settings and running timers continue. A timer that ended meanwhile alerts
  at once. The stopwatch returns to zero.
- **Power off with timers running**: the confirmation says that running timers will be cancelled.
- **A timezone's law changes**: the built-in rule is out of date until a firmware update.

## Requirements *(mandatory)*

### Functional Requirements

**Main screen**

- **FR-001**: Main MUST show time, date, temperature, humidity, daylight saving status of the home timezone, the
  second timezone's time and place, and the next alarm. A snoozed alert counts as the next alarm and is marked as
  snoozed.
- **FR-002**: Main MUST update by itself at the chosen interval: every minute (default), every 5 minutes, or manual
  only.
- **FR-003**: With any interval other than every minute, Main MUST show the time at which it was drawn.
- **FR-004**: REFRESH MUST measure temperature and humidity again and redraw the whole screen cleanly.
- **FR-005**: Main MUST show marks for a running timer, a running stopwatch, a low battery (15% or less), muted
  sound and a missed alert, whenever they apply.

**Time and timezones**

- **FR-006**: The device MUST calculate local time and daylight saving status from built-in timezone rules, without
  a network.
- **FR-007**: The user MUST be able to choose home and second timezones by region and place.
- **FR-008**: Each timezone MUST have a daylight saving mode of Auto, On or Off. This feature always uses Auto and
  offers no menu to change it.
- **FR-009**: A timezone without daylight saving MUST show DST OFF.
- **FR-010**: If the time is unknown, the device MUST say so, and alarms MUST be shown as inactive until it is set.

**Apps, buttons and settings**

- **FR-011**: FUNCT MUST move through Main, Alarms, Timers and Stopwatch in that order and then back to Main.
  Holding it MUST return to Main.
- **FR-012**: Buttons MUST act as listed in the Button Model.
- **FR-013**: Every screen MUST label each button that has a job, beside that button.
- **FR-014**: Holding SET for 3 seconds MUST open the settings of the current app. There MUST NOT be a global
  settings app.
- **FR-015**: Main's settings MUST contain time, date, home and second timezone, 12/24-hour, °C/°F, date format and
  first day of the week, followed by volume, update interval and power off.
- **FR-016**: Alarm settings MUST contain the snooze length. Timer settings MUST contain the default length of each
  timer.
- **FR-017**: Alarms, settings and timer defaults MUST survive restart, power off and an empty battery.
- **FR-018**: Alarms, Timers and a stopped Stopwatch MUST return to Main after 2 minutes without a button press.

**Alarms**

- **FR-019**: The device MUST start with no alarms and allow up to 10.
- **FR-020**: Each alarm MUST have a time, an on/off state, and one repeat type: once at the next such time, daily,
  chosen weekdays, one specific date, or monthly on a chosen day.
- **FR-021**: A monthly alarm on the 29th, 30th or 31st MUST ring on the last day of any shorter month.
- **FR-022**: A once or specific-date alarm MUST switch itself off after it has rung, and stay in the list.

**Alerts**

- **FR-023**: Alarms and timers MUST alert from every screen and while the device sleeps.
- **FR-024**: While an alert rings, SET MUST stop it and any other button MUST snooze it for the snooze length.
- **FR-025**: An unanswered alert MUST ring for 1 minute, snooze by itself up to 3 times, and then be shown as
  missed.
- **FR-026**: Alerts due at the same time MUST each be shown.

**Timers and stopwatch**

- **FR-027**: There MUST be 3 timers, each settable from 1 second to 99:59:59, able to run at the same time.
- **FR-028**: Running timers MUST continue after an unexpected restart. A timer that ended meanwhile MUST alert at
  once.
- **FR-029**: The stopwatch MUST show hundredths of a second when stopped and MUST use the moment of the button
  press.
- **FR-030**: The stopwatch MUST keep up to 20 laps. Further presses of LAP MUST NOT affect timing, and the screen
  MUST say that the list is full.
- **FR-031**: Clock, timezone and daylight saving changes MUST NOT affect timers or the stopwatch.

**Power**

- **FR-032**: The press that wakes the device MUST also do its job.
- **FR-033**: Power off MUST need confirmation and MUST say that alarms will not ring while the device is off.
- **FR-034**: The clock MUST keep the time while the device is off, as long as the battery is connected and not
  empty.

### Key Entities

- **Clock settings**: home timezone, second timezone, daylight saving mode for each, time format, date format,
  temperature unit, first day of the week.
- **Device settings**: volume, screen update interval.
- **Timezone**: region, place, normal offset from UTC, and the rule for when daylight saving starts and ends.
- **Alarm**: time, repeat type with its weekdays, date or day of the month, and on/off state.
- **Timer**: number (1 to 3), default length, current length, state (ready, running, paused), and end moment or
  remaining time.
- **Stopwatch**: state (zero, running, stopped), elapsed time, and laps.
- **Alert**: its alarm or timer, when it was due, state (ringing, snoozed, stopped, missed), and number of snoozes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the 1-minute interval, the time on the screen is never more than 5 seconds behind the device's
  own clock at any minute change.
- **SC-002**: Over a 7-day test on the real device, every due alarm rings, each within 2 seconds of its moment.
- **SC-003**: A timer of 1 hour ends within 1 second of a reference clock.
- **SC-004**: Stopwatch results are within 0.1 seconds of a reference over 10 minutes.
- **SC-005**: The clock drifts by no more than 2 seconds per day at room temperature.
- **SC-006**: A person who has never used the device can set time, date and both timezones in under 3 minutes,
  using only the labels on the screen.
- **SC-007**: Every button press gives a visible or audible response within 1 second, including from sleep.
- **SC-008**: With the 1-minute interval and ordinary use (two alerts and 20 button presses a day), a 500 mAh
  battery lasts at least 7 days.
- **SC-009**: Alarm times and daylight saving status are correct for every DST change in the built-in timezones
  over the next 10 years, compared with the public timezone database.

## Assumptions

- **Starting values**: 24-hour, °C, YYYY-MM-DD, week starts on Monday, 10-minute snooze, medium volume, 1-minute
  updates, and timers of 1, 5 and 10 minutes.
- **Starting timezones**: both are UTC until the user chooses them.
- **Alarm timezone**: alarms always use the home timezone.
- **Timer alerts** can be snoozed like alarms, using the same snooze length.
- **Temperature** is measured inside the device, so it reads warmer when carried in a pocket.
- **Battery size** is not known yet. SC-008 assumes 500 mAh, and the real figure will be measured on the board.
- **Sound only**: the first board has no vibration motor, so alerts use the speaker and the screen.
- **Language**: screens are in English. Alarms and timers have no custom names.
- **Two added buttons** must be wired to the board before the hardware checks.

### Out of Scope

- Pomodoro (feature 002) and the breathing timer (feature 003).
- Wi-Fi time synchronization and any other network use.
- The menu for changing the daylight saving mode by hand.
- Boards other than the first one and the simulator.
