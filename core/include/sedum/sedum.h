// The core of Sedum: an event goes in, the changed state and a list of effects come out.
// See specs/001-daily-clock/contracts/core.md. No hardware, no waiting, no allocation.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SED_MAX_ALARMS  10
#define SED_TIMERS      3
#define SED_MAX_LAPS    20
#define SED_ALERTS      (SED_MAX_ALARMS + SED_TIMERS)
#define SED_MAX_TIMER_S (99 * 3600 + 59 * 60 + 59)
#define SED_NEVER       INT64_MAX
// 8 KB of slow memory stays powered during deep sleep; the last picture needs 5,000 bytes of it.
#define SED_MAX_STATE_BYTES 2048

typedef enum { SED_BTN_FUNCT, SED_BTN_PLUS, SED_BTN_MINUS, SED_BTN_SET, SED_BTN_COUNT } sed_button;

// ---- settings and data (data-model.md) ----

typedef enum { SED_DST_AUTO, SED_DST_ON, SED_DST_OFF } sed_dst_mode;
typedef enum {
    SED_DATE_NAME, // with the month's name, in the order of the language
    SED_DATE_YMD,
    SED_DATE_DMY_DOT,
    SED_DATE_DMY_SLASH,
    SED_DATE_MDY_SLASH,
    SED_DATE_FORMATS
} sed_date_format;
// What Main shows for a while: the face, what the hands cover together with the day of the moon, or the calendar.
typedef enum { SED_LOOK_FACE, SED_LOOK_INFO, SED_LOOK_CALENDAR } sed_look;
// How Main shows the time. One hand: only the hour hand, read on a finer scale.
typedef enum { SED_FACE_DIGITAL, SED_FACE_12, SED_FACE_24, SED_FACE_ONE_12, SED_FACE_ONE_24, SED_FACES } sed_face;
typedef enum { SED_LANG_EN, SED_LANG_RU, SED_LANG_FR, SED_LANG_ES, SED_LANG_DE, SED_LANGS } sed_language;
typedef enum { SED_UPDATE_1_MIN, SED_UPDATE_5_MIN, SED_UPDATE_MANUAL, SED_UPDATES } sed_update_interval;

typedef struct {
    uint16_t home_zone, second_zone; // positions in the built-in table; stored by name
    uint8_t home_dst, second_dst;    // sed_dst_mode
    bool hour12, fahrenheit, week_from_sunday;
    uint8_t date_format; // sed_date_format
    uint8_t face;        // sed_face
    uint8_t language;    // sed_language
} sed_clock_settings;

typedef struct {
    uint8_t volume; // 0 (muted) to 10
    uint8_t update_interval;
    uint8_t snooze_minutes; // 1 to 30
    uint8_t turned;         // quarter turns of the picture, clockwise
} sed_device_settings;

typedef enum { SED_ONCE, SED_DAILY, SED_WEEKDAYS, SED_ON_DATE, SED_MONTHLY, SED_REPEATS } sed_repeat;

typedef struct {
    bool enabled;
    uint8_t hour, minute;
    uint8_t repeat;    // sed_repeat
    uint8_t weekdays;  // bit 0 = Monday
    uint8_t month_day; // 1 to 31
    uint16_t year;     // for SED_ON_DATE
    uint8_t month, day;
} sed_alarm;

typedef enum { SED_TIMER_READY, SED_TIMER_RUNNING, SED_TIMER_PAUSED } sed_timer_state;

typedef struct {
    uint32_t default_s, length_s;
    uint8_t state;     // sed_timer_state
    int64_t end;       // steady ms, when running
    int64_t remaining; // ms, when paused
} sed_timer;

typedef enum { SED_SW_ZERO, SED_SW_RUNNING, SED_SW_STOPPED } sed_stopwatch_state;

typedef struct {
    uint8_t state;
    uint8_t lap_count;
    uint8_t lap_page; // for looking at older laps
    bool laps_full;   // LAP was pressed with a full list
    int64_t started;  // steady ms of the press
    int64_t collected;
    int64_t lap[SED_MAX_LAPS]; // total time at each lap
} sed_stopwatch;

typedef enum {
    SED_ALERT_NONE,
    SED_ALERT_WAITING,
    SED_ALERT_RINGING,
    SED_ALERT_SNOOZED,
    SED_ALERT_MISSED
} sed_alert_state;

// Positions 0..9 belong to the alarms, 10..12 to the timers.
typedef struct {
    uint8_t state;
    uint8_t auto_snoozes;
    uint8_t hour, minute; // what an alarm shows while it rings
    int64_t due;          // steady ms
    int64_t until;        // steady ms: end of ringing or of the snooze
} sed_alert;

typedef struct {
    bool climate_present, battery_present, wifi, bluetooth;
    int16_t temp_centi; // hundredths of a degree Celsius
    uint8_t humidity, battery;
    int64_t drawn_at; // UTC seconds of the last drawing
} sed_status;

// ---- screen state ----

typedef enum { SED_APP_MAIN, SED_APP_ALARMS, SED_APP_TIMERS, SED_APP_STOPWATCH, SED_APPS } sed_app;
typedef enum { SED_MODE_VIEW, SED_MODE_LIST, SED_MODE_EDIT, SED_MODE_CONFIRM } sed_mode;
typedef enum { SED_FORM_SETTINGS, SED_FORM_ALARM } sed_form;

typedef struct {
    uint8_t app, mode, form, row;
    uint8_t edit_from; // mode to return to after editing
    uint8_t field;     // what is being edited or confirmed
    uint8_t part;      // which part of it, such as hours or minutes
    uint8_t message;   // sed_message, shown until the next press
    int32_t value[7];  // unsaved value
    uint8_t alarm_row; // selection in the alarm list
    uint8_t alarm;     // alarm being edited; equal to alarm_count for a new one
    sed_alarm draft;
    uint8_t timer;      // selected timer
    int64_t idle_since; // steady ms
    uint8_t look;       // sed_look
    int16_t month;      // shown in the calendar: year * 12 + month from 0
} sed_nav;

typedef struct {
    uint8_t phase;
    uint8_t repeats;
    int64_t at;   // steady ms: when to act next
    int64_t down; // steady ms of the press
} sed_press;

typedef struct {
    uint32_t magic;
    bool clock_known;
    bool records_damaged;
    uint8_t partials; // partial updates since the last full one
    int8_t ringing;   // alert position, or -1
    uint8_t alarm_count;
    int64_t now;            // chip ms of the latest event
    int64_t correction;     // chip ms minus steady ms
    int64_t alarms_checked; // UTC s: alarms up to here have been handled
    int64_t drawn_steady;
    sed_clock_settings clock;
    sed_device_settings device;
    sed_alarm alarm[SED_MAX_ALARMS];
    sed_timer timer[SED_TIMERS];
    sed_stopwatch stopwatch;
    sed_alert alert[SED_ALERTS];
    sed_status status;
    sed_nav nav;
    sed_press press[SED_BTN_COUNT];
} sed_state;

_Static_assert(sizeof(sed_state) <= SED_MAX_STATE_BYTES, "state must fit the memory kept during deep sleep");

// ---- events ----

typedef enum { SED_EV_START, SED_EV_BUTTON, SED_EV_TIME, SED_EV_CLIMATE, SED_EV_BATTERY, SED_EV_RADIO } sed_event_type;

typedef struct {
    sed_event_type type;
    int64_t at; // the clock chip's time in ms, UTC
    union {
        struct {
            bool clock_known;
            bool unexpected; // restarted by itself, rather than switched on
        } start;
        struct {
            sed_button id;
            bool down;
        } button;
        struct {
            bool present;
            int16_t temp_centi;
            uint8_t humidity;
        } climate;
        struct {
            bool present;
            uint8_t percent;
        } battery;
        struct {
            bool wifi, bluetooth;
        } radio;
    } u;
} sed_event;

// ---- effects ----

typedef enum { SED_REDRAW_NONE, SED_REDRAW_PARTIAL, SED_REDRAW_FULL } sed_redraw;
typedef enum { SED_SOUND_KEEP, SED_SOUND_STOP, SED_SOUND_ALARM, SED_SOUND_TIMER } sed_sound;
typedef enum { SED_SLEEP_DEEP, SED_SLEEP_LIGHT, SED_SLEEP_AWAKE } sed_sleep;
typedef enum { SED_REC_CLOCK, SED_REC_DEVICE, SED_REC_ALARMS, SED_REC_TIMERS, SED_RECORDS } sed_record;

typedef struct {
    sed_redraw redraw; // draw after measuring, so that new values are included
    sed_sound sound;
    uint8_t volume;
    uint8_t save; // bit per sed_record
    bool measure_climate, measure_battery;
    bool set_clock;
    int64_t clock_utc; // new time for the clock chip, seconds
    int64_t next_wake; // chip ms, or SED_NEVER
    sed_sleep sleep;   // deepest sleep allowed until then
    bool power_off;
} sed_effects;

// Starting values. Call before loading records and before the START event.
void sed_init(sed_state *s);

// True if the retained memory holds a state that can be continued.
bool sed_state_valid(const sed_state *s);

void sed_handle(sed_state *s, const sed_event *e, sed_effects *out);

// Stored records. Writing returns the size, at most SED_RECORD_MAX.
#define SED_RECORD_MAX 256
size_t sed_record_write(const sed_state *s, sed_record id, uint8_t buf[SED_RECORD_MAX]);
// A damaged or unknown record leaves the starting values in place and returns false.
bool sed_record_read(sed_state *s, sed_record id, const uint8_t *buf, size_t size);

// When the next alarm, timer or snooze is due, in chip ms, or SED_NEVER.
int64_t sed_next_alert(const sed_state *s);

// UTC seconds and steady ms for a chip time.
int64_t sed_utc(int64_t chip_ms);
int64_t sed_steady(const sed_state *s, int64_t chip_ms);
