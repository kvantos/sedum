// Shared inside the core only.
#pragma once

#include "sedum/calendar.h"
#include "sedum/faces.h"
#include "sedum/i18n.h"
#include "sedum/sedum.h"
#include "sedum/timezone.h"
#include "sedum/view.h"

#define _(text)       sed_tr(s->clock.language, text)
#define C_(ctx, text) sed_tr(s->clock.language, ctx SED_CTX text)
#define COUNT(a)      (sizeof(a) / sizeof((a)[0]))

// ---- jobs: what a button does on the current screen. Labels come from the same list, so they cannot disagree. ----
typedef enum {
    JOB_NONE,
    JOB_NEXT_APP,
    JOB_HOME,
    JOB_REFRESH,
    JOB_INFO,
    JOB_CALENDAR,
    JOB_FACE, // back from one of these two
    JOB_NEXT_MONTH,
    JOB_LAST_MONTH,
    JOB_SETTINGS,
    JOB_UP,
    JOB_DOWN,
    JOB_EDIT,
    JOB_ADD,
    JOB_START,
    JOB_PAUSE,
    JOB_STOP,
    JOB_NEXT_TIMER,
    JOB_RESET,
    JOB_LAP,
    JOB_OLDER,
    JOB_MORE,
    JOB_LESS,
    JOB_BACK,
    JOB_OPEN, // a field of the list
    JOB_OK,
    JOB_YES,
    JOB_NO,
    JOB_ALERT_STOP,
    JOB_SNOOZE,
    JOB_COUNT
} sed_job;

sed_job sed_job_for(const sed_state *s, sed_button b, bool held);
const char *sed_job_label(const sed_state *s, sed_job job);
bool sed_job_repeats(sed_job job);
bool sed_has_bar(const sed_state *s); // every screen except Main's faces

// ---- fields of settings and alarm editing ----
typedef enum {
    F_TIME,
    F_DATE,
    F_HOME,
    F_SECOND,
    F_HOUR_FORMAT,
    F_TEMPERATURE,
    F_DATE_FORMAT,
    F_WEEK_START,
    F_LANGUAGE,
    F_FACE,
    F_VOLUME, // from here on in the record of the device
    F_TURNED,
    F_INTERVAL,
    F_POWER_OFF,
    F_SNOOZE,
    F_TIMER_1,
    F_TIMER_2,
    F_TIMER_3,
    F_TIMER_LENGTH,
    F_ALARM_ON,
    F_ALARM_TIME,
    F_ALARM_REPEAT,
    F_ALARM_DAYS,
    F_ALARM_DATE,
    F_ALARM_MONTH_DAY,
    F_ALARM_DELETE
} sed_field;
#define MAX_FIELDS 14

typedef enum { MSG_NONE, MSG_PAST, MSG_NO_DAY, MSG_NO_CLOCK, MSG_LAPS_FULL } sed_message;

int sed_form_fields(const sed_state *s, uint8_t fields[MAX_FIELDS]);
void sed_field_open(sed_state *s, uint8_t field);
bool sed_field_at_limit(const sed_state *s, int direction); // nothing more in this direction
void sed_field_step(sed_state *s, int direction, int speed);
void sed_field_ok(sed_state *s, sed_effects *out); // next part, or save
void sed_field_confirmed(sed_state *s, sed_effects *out);
const char *sed_field_name(const sed_state *s, uint8_t field);
void sed_field_text(const sed_state *s, uint8_t field, char *buf, size_t size);
void sed_field_view(const sed_state *s, sed_view *v);

// ---- time ----
int64_t sed_home_local(const sed_state *s, int64_t utc);
void sed_clock_set(sed_state *s, int64_t new_utc, sed_effects *out);

// ---- alarms and alerts ----
#define ALARM_NEVER INT64_MAX
int64_t sed_alarm_next(const sed_state *s, const sed_alarm *a, int64_t after_utc);
void sed_alarms_check(sed_state *s, sed_effects *out);
int64_t sed_alarms_next(const sed_state *s, int *which);          // UTC s, from the last check
uint32_t sed_alarm_days(const sed_state *s, int year, int month); // days on which one will ring; bit 0 is the 1st
void sed_alerts_check(sed_state *s, sed_effects *out);
int64_t sed_alerts_next(const sed_state *s); // steady ms
void sed_alert_stop(sed_state *s, sed_effects *out);
void sed_alert_snooze(sed_state *s, bool by_itself, sed_effects *out);
void sed_alert_remove(sed_state *s, int which, sed_effects *out);
void sed_alert_raise(sed_state *s, int which, int64_t due_steady);

// ---- timers and stopwatch ----
void sed_timers_check(sed_state *s, sed_effects *out);
int64_t sed_timer_left(const sed_timer *t, int64_t steady);
int64_t sed_stopwatch_time(const sed_stopwatch *w, int64_t steady);
void sed_stopwatch_job(sed_state *s, sed_job job, int64_t steady);
void sed_timer_job(sed_state *s, sed_job job, sed_effects *out);

// ---- helpers ----
void sed_need_redraw(sed_effects *out, sed_redraw kind);
void sed_save(sed_effects *out, sed_record r);
void sed_append(char *buf, size_t size, const char *format, ...) __attribute__((format(printf, 3, 4)));
void sed_format_time(const sed_state *s, int hour, int minute, char *buf, size_t size);
// Jan 1 | January 1 | Jan 1, 2027 | January 1, 2027
typedef enum { DATE_SHORT, DATE_DAY, DATE_YEAR, DATE_LONG } date_style;
typedef struct {
    uint8_t order[3];           // 0 year, 1 month, 2 day, as they follow each other in the text
    uint8_t from[3], length[3]; // bytes, by position
} date_parts;
// Adds to buf. parts may be NULL.
void sed_format_date(const sed_state *s, int year, int month, int day, date_style style, char *buf, size_t size,
                     date_parts *parts);
int sed_face_index(uint8_t number);                 // in the list of faces; 0 if there is no such face any more
int sed_weekday_at(const sed_state *s, int column); // with the chosen first day of the week
const char *sed_weekday_short(const sed_state *s, int weekday);
const char *sed_place(const sed_state *s, uint16_t zone);
