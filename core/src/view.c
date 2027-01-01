// Turns the state into finished text for the UI.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "internal.h"
#include "sedum/city.h"

#define LOW_BATTERY 15

void sed_append(char *buf, size_t size, const char *format, ...)
{
    size_t used = strlen(buf);
    va_list args;
    va_start(args, format);
    vsnprintf(buf + used, size - used, format, args);
    va_end(args);
}

void sed_format_time(const sed_state *s, int hour, int minute, char *buf, size_t size)
{
    if (!s->clock.hour12) sed_append(buf, size, "%02d:%02d", hour, minute);
    else sed_append(buf, size, "%02d:%02d %s", (hour + 11) % 12 + 1, minute, hour < 12 ? "AM" : "PM");
}

// The month on its own, which has another form than with a day in some languages.
static const char *month_alone(const sed_state *s, int month)
{
    static const char *const names[12] = {
        NC_("month alone", "January"), NC_("month alone", "February"), NC_("month alone", "March"),
        NC_("month alone", "April"),   NC_("month alone", "May"),      NC_("month alone", "June"),
        NC_("month alone", "July"),    NC_("month alone", "August"),   NC_("month alone", "September"),
        NC_("month alone", "October"), NC_("month alone", "November"), NC_("month alone", "December")};
    return _(names[month - 1]);
}

static const char *month_name(const sed_state *s, int month, bool full)
{
    static const char *const names[2][12] = {
        {NC_("month, short", "Jan"), NC_("month, short", "Feb"), NC_("month, short", "Mar"), NC_("month, short", "Apr"),
         NC_("month, short", "May"), NC_("month, short", "Jun"), NC_("month, short", "Jul"), NC_("month, short", "Aug"),
         NC_("month, short", "Sep"), NC_("month, short", "Oct"), NC_("month, short", "Nov"),
         NC_("month, short", "Dec")},
        {NC_("month", "January"), NC_("month", "February"), NC_("month", "March"), NC_("month", "April"),
         NC_("month", "May"), NC_("month", "June"), NC_("month", "July"), NC_("month", "August"),
         NC_("month", "September"), NC_("month", "October"), NC_("month", "November"), NC_("month", "December")}};
    return _(names[full][month - 1]);
}

void sed_format_date(const sed_state *s, int y, int m, int d, date_style style, char *buf, size_t size,
                     date_parts *parts)
{
    static const char *const patterns[SED_DATE_FORMATS][2] = {{NC_("date", "{m} {d}"), NC_("date", "{m} {d}, {y}")},
                                                              {"{m}-{d}", "{y}-{m}-{d}"},
                                                              {"{d}.{m}", "{d}.{m}.{y}"},
                                                              {"{d}/{m}", "{d}/{m}/{y}"},
                                                              {"{m}/{d}", "{m}/{d}/{y}"}};
    bool named = s->clock.date_format == SED_DATE_NAME;
    const char *p = _(patterns[s->clock.date_format][style == DATE_YEAR || style == DATE_LONG]);
    for (int n = 0; *p; p++) {
        if (p[0] != '{') {
            sed_append(buf, size, "%c", *p);
            continue;
        }
        size_t from = strlen(buf);
        if (p[1] == 'y') sed_append(buf, size, "%04d", y);
        else if (p[1] == 'm' && named)
            sed_append(buf, size, "%s", month_name(s, m, style == DATE_LONG || style == DATE_DAY));
        else sed_append(buf, size, named ? "%d" : "%02d", p[1] == 'm' ? m : d);
        if (parts && n < 3) {
            parts->order[n] = p[1] == 'y' ? 0 : p[1] == 'm' ? 1 : 2;
            parts->from[n] = (uint8_t)from;
            parts->length[n] = (uint8_t)(strlen(buf) - from);
        }
        n++;
        p += 2;
    }
}

const char *sed_weekday_short(const sed_state *s, int weekday)
{
    static const char *const names[] = {NC_("weekday", "Mon"), NC_("weekday", "Tue"), NC_("weekday", "Wed"),
                                        NC_("weekday", "Thu"), NC_("weekday", "Fri"), NC_("weekday", "Sat"),
                                        NC_("weekday", "Sun")};
    return _(names[weekday]);
}

const char *sed_place(const sed_state *s, uint16_t zone)
{
    const char *name = sed_city_names[s->clock.language][zone];
    return name ? name : sed_zones[zone].place;
}

const char *sed_job_label(const sed_state *s, sed_job job)
{
    static const char *const labels[JOB_COUNT] = {[JOB_NEXT_APP] = NC_("button", "NEXT"),
                                                  [JOB_HOME] = NC_("button", "HOME"),
                                                  [JOB_CALENDAR] = NC_("button", "CALENDAR"),
                                                  [JOB_SETTINGS] = NC_("button", "SETUP"),
                                                  [JOB_UP] = NC_("button", "UP"),
                                                  [JOB_DOWN] = NC_("button", "DOWN"),
                                                  [JOB_EDIT] = NC_("button", "EDIT"),
                                                  [JOB_ADD] = NC_("button", "ADD"),
                                                  [JOB_START] = NC_("button", "START"),
                                                  [JOB_PAUSE] = NC_("button", "PAUSE"),
                                                  [JOB_STOP] = NC_("button", "STOP"),
                                                  [JOB_RESET] = NC_("button", "RESET"),
                                                  [JOB_LAP] = NC_("button", "LAP"),
                                                  [JOB_OLDER] = NC_("button", "OLDER"),
                                                  [JOB_BACK] = NC_("button", "BACK"),
                                                  [JOB_OK] = NC_("button", "SET"),
                                                  [JOB_INFO] = NC_("button", "INFO"),
                                                  [JOB_FACE] = NC_("button", "BACK"),
                                                  [JOB_OPEN] = NC_("button", "EDIT"),
                                                  [JOB_YES] = NC_("button", "YES"),
                                                  [JOB_NO] = NC_("button", "NO"),
                                                  [JOB_ALERT_STOP] = NC_("button", "STOP"),
                                                  [JOB_SNOOZE] = NC_("button", "SNOOZE")};
    if (job == JOB_NONE || job == JOB_REFRESH) return ""; // refreshing by hand is rarely needed: no label
    if (job == JOB_NEXT_TIMER) {                          // names the timer it leads to
        static const char *const timers[SED_TIMERS] = {NC_("button", "→TIMER 1"), NC_("button", "→TIMER 2"),
                                                       NC_("button", "→TIMER 3")};
        return _(timers[(s->nav.timer + 1) % SED_TIMERS]);
    }
    if (job == JOB_OPEN) { // two rows are not values but something to do
        uint8_t fields[MAX_FIELDS];
        int count = sed_form_fields(s, fields), f = s->nav.row < count ? fields[s->nav.row] : F_TIME;
        if (f == F_POWER_OFF || f == F_ALARM_DELETE) return C_("button", "OK");
    }
    if (job == JOB_NEXT_MONTH) return "→";
    if (job == JOB_LAST_MONTH) return "←";
    if (job == JOB_MORE) return "+";
    if (job == JOB_LESS) return "−";
    return _(labels[job]);
}

static void clock_text(int64_t ms, bool hundredths, char *buf, size_t size)
{
    int64_t t = ms / 1000;
    int h = (int)(t / 3600), m = (int)(t / 60 % 60), sec = (int)(t % 60);
    if (h) sed_append(buf, size, "%d:%02d:%02d", h, m, sec);
    else sed_append(buf, size, "%02d:%02d", m, sec);
    if (hundredths) sed_append(buf, size, ".%02d", (int)(ms / 10 % 100));
}

static void length_text(int64_t ms, char *buf, size_t size)
{
    int t = (int)((ms + 999) / 1000);
    sed_append(buf, size, "%02d:%02d:%02d", t / 3600, t / 60 % 60, t % 60);
}

// ---- top bar, also used for Main's own values ----

static void status_view(const sed_state *s, int64_t utc, sed_view *v)
{
    v->battery = s->status.battery_present ? (int8_t)s->status.battery : -1;
    v->battery_low = s->status.battery_present && s->status.battery <= LOW_BATTERY;
    v->wifi = s->status.wifi;
    v->bluetooth = s->status.bluetooth;
    if (!s->clock_known) {
        sed_append(v->time, sizeof v->time, "--:--");
        return;
    }
    sed_civil c = sed_civil_from_seconds(sed_home_local(s, utc));
    sed_append(v->date, sizeof v->date, "%s, ", sed_weekday_short(s, c.weekday));
    sed_format_date(s, c.year, c.month, c.day, v->has_bar ? DATE_SHORT : DATE_LONG, v->date, sizeof v->date, NULL);
    if (v->has_bar) {
        sed_format_time(s, c.hour, c.minute, v->time, sizeof v->time);
        return;
    }
    int hour = s->clock.hour12 ? (c.hour + 11) % 12 + 1 : c.hour;
    sed_append(v->time, sizeof v->time, "%02d:%02d", hour, c.minute);
    if (s->clock.hour12) sed_append(v->am_pm, sizeof v->am_pm, "%s", c.hour < 12 ? "AM" : "PM");
}

// ---- Main ----

// The next alarm or snooze in UTC seconds, or ALARM_NEVER.
static int64_t next_ring(const sed_state *s, bool *is_snooze)
{
    int64_t when = sed_alarms_next(s, NULL), snoozed = SED_NEVER;
    for (int i = 0; i < SED_ALERTS; i++)
        if (s->alert[i].state == SED_ALERT_SNOOZED && s->alert[i].until < snoozed) snoozed = s->alert[i].until;
    *is_snooze = snoozed != SED_NEVER && (when == ALARM_NEVER || snoozed + s->correction <= when * 1000);
    return *is_snooze ? sed_utc(snoozed + s->correction) : when;
}

// The weekday if it is less than a week away, otherwise the date.
static void day_text(const sed_state *s, int64_t when, int64_t utc, char *buf, size_t size)
{
    int64_t local = sed_home_local(s, when);
    sed_civil c = sed_civil_from_seconds(local);
    if (sed_floor_div(local, 86400) - sed_floor_div(sed_home_local(s, utc), 86400) < 7)
        sed_append(buf, size, "%s", sed_weekday_short(s, c.weekday));
    else sed_format_date(s, c.year, c.month, c.day, DATE_SHORT, buf, size, NULL);
}

static void climate_text(const sed_state *s, sed_view *v)
{
    char unit = s->clock.fahrenheit ? 'F' : 'C';
    const sed_status *t = &s->status;
    if (!t->climate_present) {
        sed_append(v->temperature, sizeof v->temperature, "--°%c", unit);
        sed_append(v->humidity, sizeof v->humidity, "--%%");
        sed_append(v->dial_climate, sizeof v->dial_climate, "--%c/--%%", unit);
        return;
    }
    int tenths = s->clock.fahrenheit ? t->temp_centi * 9 / 5 + 3200 : t->temp_centi;
    tenths = (tenths + (tenths < 0 ? -5 : 5)) / 10;
    int size = tenths < 0 ? -tenths : tenths;
    sed_append(v->temperature, sizeof v->temperature, "%s%d.%d°%c", tenths < 0 ? "-" : "", size / 10, size % 10, unit);
    sed_append(v->humidity, sizeof v->humidity, "%d%%", t->humidity);
    sed_append(v->dial_climate, sizeof v->dial_climate, "%d%c/%d%%", tenths / 10, unit, t->humidity);
}

static void main_view(const sed_state *s, int64_t utc, sed_view *v)
{
    v->screen = SED_SCREEN_MAIN;
    v->moon = -1;
    v->mark_muted = s->device.volume == 0;
    v->mark_stopwatch = s->stopwatch.state == SED_SW_RUNNING;
    for (int i = 0; i < SED_TIMERS; i++) v->mark_timer |= s->timer[i].state == SED_TIMER_RUNNING;
    for (int i = 0; i < SED_ALERTS; i++) v->mark_missed |= s->alert[i].state == SED_ALERT_MISSED;
    climate_text(s, v);
    if (!s->clock_known) {
        v->clock_unset = true;
        sed_append(v->message, sizeof v->message, "%s", _("The clock is not set. Hold SET for 3 seconds."));
        if (s->alarm_count) sed_append(v->alarm, sizeof v->alarm, "%s", _("Alarms are inactive"));
        return;
    }
    v->face = sed_faces[sed_face_index(s->clock.face)].number;
    v->info = s->nav.look == SED_LOOK_INFO;
    v->moon = (int16_t)sed_moon_angle(utc);
    v->moon_day = (uint8_t)sed_moon_day(utc);
    sed_append(v->moon_day_text, sizeof v->moon_day_text, "%d", v->moon_day);
    v->moon_south = sed_zones[s->clock.home_zone].south;
    bool dst, second_dst;
    sed_zone_offset(s->clock.home_zone, s->clock.home_dst, utc, &dst);
    sed_append(v->home, sizeof v->home, "%s", sed_place(s, s->clock.home_zone));
    if (dst) sed_append(v->dst, sizeof v->dst, "%s", _("DST"));

    int64_t home = sed_home_local(s, utc);
    sed_civil h = sed_civil_from_seconds(home);
    v->minutes = (int16_t)(h.hour * 60 + h.minute);
    sed_append(v->dial_weekday, sizeof v->dial_weekday, "%s", sed_weekday_short(s, h.weekday));
    sed_append(v->dial_day, sizeof v->dial_day, "%d", h.day);
    sed_format_date(s, h.year, h.month, h.day, DATE_DAY, v->dial_date, sizeof v->dial_date, NULL);

    int64_t there = utc + sed_zone_offset(s->clock.second_zone, s->clock.second_dst, utc, &second_dst);
    sed_civil c = sed_civil_from_seconds(there);
    v->second_minutes = (int16_t)(c.hour * 60 + c.minute);
    sed_append(v->second_name, sizeof v->second_name, "%s", sed_place(s, s->clock.second_zone));
    sed_format_time(s, c.hour, c.minute, v->second_time, sizeof v->second_time);
    if (second_dst) sed_append(v->second_time, sizeof v->second_time, " %s", _("DST"));
    sed_format_date(s, c.year, c.month, c.day, DATE_SHORT, v->second_date, sizeof v->second_date, NULL);
    sed_format_date(s, c.year, c.month, c.day, DATE_DAY, v->dial_second_date, sizeof v->dial_second_date, NULL);

    int64_t when = next_ring(s, &v->snoozed);
    if (when == ALARM_NEVER) {
        sed_append(v->alarm, sizeof v->alarm, "%s", _("No alarm set"));
    } else {
        sed_civil a = sed_civil_from_seconds(sed_home_local(s, when));
        day_text(s, when, utc, v->alarm_day, sizeof v->alarm_day);
        sed_format_time(s, a.hour, a.minute, v->alarm_time, sizeof v->alarm_time);
        sed_append(v->alarm, sizeof v->alarm, "%s %s %s", v->snoozed ? _("Snoozed") : _("Alarm"), v->alarm_day,
                   v->alarm_time);
    }
    if (s->device.update_interval != SED_UPDATE_1_MIN) {
        char time[16] = "";
        sed_format_time(s, h.hour, h.minute, time, sizeof time);
        sed_append(v->as_of, sizeof v->as_of, _("as of %s"), time);
    }
}

// ---- other screens ----

static void calendar_view(const sed_state *s, int64_t utc, sed_view *v)
{
    int year = s->nav.month / 12, month = s->nav.month % 12 + 1;
    v->screen = SED_SCREEN_CALENDAR;
    sed_append(v->title, sizeof v->title, "%s %d", month_alone(s, month), year);
    int first = sed_weekday(sed_days_from_date(year, month, 1));
    for (int i = 0; i < 7; i++) {
        int weekday = sed_weekday_at(s, i);
        sed_append(v->column[i], sizeof v->column[i], "%s", sed_weekday_short(s, weekday));
        if (weekday == first) v->first_column = (uint8_t)i;
    }
    v->days = (uint8_t)sed_days_in_month(year, month);
    sed_civil now = sed_civil_from_seconds(sed_home_local(s, utc));
    if (now.year == year && now.month == month) v->today = now.day;
    v->alarm_days = sed_alarm_days(s, year, month);
}

// Chooses which rows are visible, and returns the first.
static int scroll(sed_view *v, int selected, int count)
{
    int first = selected < SED_ROWS ? 0 : selected - SED_ROWS + 1;
    v->rows = (uint8_t)(count - first < SED_ROWS ? count - first : SED_ROWS);
    v->selected = (int8_t)(selected - first);
    v->more_above = first > 0;
    v->more_below = first + v->rows < count;
    return first;
}

static void repeat_text(const sed_state *s, const sed_alarm *a, char *buf, size_t size)
{
    sed_state as = *s;
    as.nav.draft = *a;
    if (a->repeat == SED_WEEKDAYS) {
        if (a->weekdays == 0x1F) sed_append(buf, size, "%s-%s", sed_weekday_short(s, 0), sed_weekday_short(s, 4));
        else if (a->weekdays == 0x60) sed_append(buf, size, "%s-%s", sed_weekday_short(s, 5), sed_weekday_short(s, 6));
        else {
            int n = 0, day = 0;
            for (int d = 0; d < 7; d++)
                if (a->weekdays >> d & 1) n++, day = d;
            if (n == 1) sed_append(buf, size, "%s", sed_weekday_short(s, day));
            else sed_append(buf, size, _("%d days"), n);
        }
    } else if (a->repeat == SED_ON_DATE) {
        sed_format_date(s, a->year, a->month, a->day, DATE_YEAR, buf, size, NULL);
    } else if (a->repeat == SED_MONTHLY) {
        sed_append(buf, size, _("monthly, %d"), a->month_day);
    } else {
        char text[48];
        sed_field_text(&as, F_ALARM_REPEAT, text, sizeof text);
        sed_append(buf, size, "%s", text);
    }
}

static void alarms_view(const sed_state *s, sed_view *v)
{
    bool can_add = s->alarm_count < SED_MAX_ALARMS;
    v->screen = SED_SCREEN_LIST;
    sed_append(v->title, sizeof v->title, "%s", _("Alarms"));
    if (!can_add) sed_append(v->title, sizeof v->title, ": %s", _("list is full"));
    int first = scroll(v, s->nav.alarm_row, s->alarm_count + can_add);
    for (int i = 0; i < v->rows; i++) {
        int n = first + i;
        if (n == s->alarm_count) {
            sed_append(v->row[i].left, sizeof v->row[i].left, "+ %s",
                       s->alarm_count ? _("Add alarm") : _("Add the first alarm"));
            continue;
        }
        const sed_alarm *a = &s->alarm[n];
        v->row[i].dimmed = !a->enabled || !s->clock_known;
        sed_format_time(s, a->hour, a->minute, v->row[i].left, sizeof v->row[i].left);
        if (v->row[i].dimmed) sed_append(v->row[i].right, sizeof v->row[i].right, "(%s) ", C_("alarm", "Off"));
        repeat_text(s, a, v->row[i].right, sizeof v->row[i].right);
    }
}

static void timers_view(const sed_state *s, int64_t steady, sed_view *v)
{
    static const char *const names[] = {N_("Timer 1"), N_("Timer 2"), N_("Timer 3")};
    v->screen = SED_SCREEN_BIG;
    sed_append(v->title, sizeof v->title, "%s", _(names[s->nav.timer]));
    length_text(sed_timer_left(&s->timer[s->nav.timer], steady), v->big, sizeof v->big);
    v->rows = SED_TIMERS;
    v->selected = (int8_t)s->nav.timer;
    for (int i = 0; i < SED_TIMERS; i++) {
        static const char *const states[] = {N_("ready"), N_("running"), N_("paused")};
        sed_append(v->row[i].left, sizeof v->row[i].left, "%d  %s", i + 1, _(states[s->timer[i].state]));
        length_text(sed_timer_left(&s->timer[i], steady), v->row[i].right, sizeof v->row[i].right);
    }
}

static void stopwatch_view(const sed_state *s, int64_t steady, sed_view *v)
{
    const sed_stopwatch *w = &s->stopwatch;
    v->screen = SED_SCREEN_BIG;
    sed_append(v->title, sizeof v->title, "%s", _("Stopwatch"));
    clock_text(sed_stopwatch_time(w, steady), w->state != SED_SW_RUNNING, v->big, sizeof v->big);
    if (w->laps_full) sed_append(v->below, sizeof v->below, "%s", _("The lap list is full"));
    int newest = w->lap_count - 1 - w->lap_page * SED_ROWS_LAPS;
    for (int i = newest; i >= 0 && v->rows < SED_ROWS_LAPS; i--) {
        int r = v->rows++;
        sed_append(v->row[r].left, sizeof v->row[r].left, "%2d  ", i + 1);
        clock_text(w->lap[i] - (i ? w->lap[i - 1] : 0), true, v->row[r].left, sizeof v->row[r].left);
        clock_text(w->lap[i], true, v->row[r].right, sizeof v->row[r].right);
    }
}

static void alert_view(const sed_state *s, sed_view *v)
{
    static const char *const names[] = {N_("Timer 1"), N_("Timer 2"), N_("Timer 3")};
    v->screen = SED_SCREEN_ALERT;
    if (s->ringing >= SED_MAX_ALARMS) {
        sed_append(v->title, sizeof v->title, "%s", _(names[s->ringing - SED_MAX_ALARMS]));
        sed_append(v->big, sizeof v->big, "00:00");
        sed_append(v->below, sizeof v->below, "%s", _("Time is up"));
    } else {
        sed_append(v->title, sizeof v->title, "%s", _("Alarm"));
        sed_format_time(s, s->alert[s->ringing].hour, s->alert[s->ringing].minute, v->big, sizeof v->big);
    }
}

static void list_view(const sed_state *s, sed_view *v)
{
    static const char *const titles[] = {N_("Settings"), N_("Alarm settings"), N_("Timer settings"), ""};
    uint8_t fields[MAX_FIELDS];
    int first = scroll(v, s->nav.row, sed_form_fields(s, fields));
    v->screen = SED_SCREEN_LIST;
    sed_append(v->title, sizeof v->title, "%s", s->nav.form == SED_FORM_ALARM ? _("Alarm") : _(titles[s->nav.app]));
    for (int i = 0; i < v->rows; i++) {
        sed_append(v->row[i].left, sizeof v->row[i].left, "%s", sed_field_name(s, fields[first + i]));
        sed_field_text(s, fields[first + i], v->row[i].right, sizeof v->row[i].right);
    }
}

static void confirm_view(const sed_state *s, sed_view *v)
{
    v->screen = SED_SCREEN_CONFIRM;
    if (s->nav.field == F_ALARM_DELETE) {
        sed_append(v->title, sizeof v->title, "%s", _("Delete this alarm?"));
        sed_format_time(s, s->nav.draft.hour, s->nav.draft.minute, v->message, sizeof v->message);
        return;
    }
    bool running = false;
    for (int i = 0; i < SED_TIMERS; i++) running |= s->timer[i].state != SED_TIMER_READY;
    sed_append(v->title, sizeof v->title, "%s", _("Switch off?"));
    sed_append(v->message, sizeof v->message, "%s", _("Alarms will not ring while it is off."));
    if (running) sed_append(v->message, sizeof v->message, "\n%s", _("Timers will be cancelled."));
}

void sed_view_build(const sed_state *s, int64_t chip_ms, sed_view *v)
{
    int64_t steady = sed_steady(s, chip_ms), utc = sed_utc(chip_ms);
    *v = (sed_view){.selected = -1, .has_bar = true};
    bool alert = s->ringing >= 0;
    v->has_bar = sed_has_bar(s);
    v->turned = s->device.turned;
    status_view(s, utc, v);
    for (int b = 0; b < SED_BTN_COUNT; b++) {
        sed_append(v->label[b].press, sizeof v->label[b].press, "%s",
                   sed_job_label(s, sed_job_for(s, (sed_button)b, false)));
        sed_append(v->label[b].hold, sizeof v->label[b].hold, "%s",
                   sed_job_label(s, sed_job_for(s, (sed_button)b, true)));
    }
    if (alert) alert_view(s, v);
    else if (s->nav.mode == SED_MODE_LIST) list_view(s, v);
    else if (s->nav.mode == SED_MODE_EDIT) v->screen = SED_SCREEN_EDIT, sed_field_view(s, v);
    else if (s->nav.mode == SED_MODE_CONFIRM) confirm_view(s, v);
    else if (s->nav.app == SED_APP_MAIN && v->has_bar) calendar_view(s, utc, v);
    else if (s->nav.app == SED_APP_MAIN) main_view(s, utc, v);
    else if (s->nav.app == SED_APP_ALARMS) alarms_view(s, v);
    else if (s->nav.app == SED_APP_TIMERS) timers_view(s, steady, v);
    else stopwatch_view(s, steady, v);
}
