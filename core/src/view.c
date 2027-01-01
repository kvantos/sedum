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

void sed_format_date(const sed_state *s, int y, int m, int d, bool with_year, char *buf, size_t size)
{
    switch (s->clock.date_format) {
    case SED_DATE_YMD:
        if (with_year) sed_append(buf, size, "%04d-", y);
        sed_append(buf, size, "%02d-%02d", m, d);
        return;
    case SED_DATE_DMY_DOT: sed_append(buf, size, "%02d.%02d", d, m); break;
    case SED_DATE_DMY_SLASH: sed_append(buf, size, "%02d/%02d", d, m); break;
    default: sed_append(buf, size, "%02d/%02d", m, d);
    }
    if (with_year) sed_append(buf, size, "%c%04d", s->clock.date_format == SED_DATE_DMY_DOT ? '.' : '/', y);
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
    static const char *const labels[JOB_COUNT] = {
        [JOB_NEXT_APP] = NC_("button", "NEXT"),   [JOB_HOME] = NC_("button", "HOME"),
        [JOB_REFRESH] = NC_("button", "REFRESH"), [JOB_SETTINGS] = NC_("button", "SETUP"),
        [JOB_UP] = NC_("button", "UP"),           [JOB_DOWN] = NC_("button", "DOWN"),
        [JOB_EDIT] = NC_("button", "EDIT"),       [JOB_ADD] = NC_("button", "ADD"),
        [JOB_START] = NC_("button", "START"),     [JOB_PAUSE] = NC_("button", "PAUSE"),
        [JOB_STOP] = NC_("button", "STOP"),       [JOB_NEXT_TIMER] = NC_("button", "TIMER"),
        [JOB_RESET] = NC_("button", "RESET"),     [JOB_LAP] = NC_("button", "LAP"),
        [JOB_OLDER] = NC_("button", "OLDER"),     [JOB_BACK] = NC_("button", "BACK"),
        [JOB_OK] = NC_("button", "OK"),           [JOB_YES] = NC_("button", "YES"),
        [JOB_NO] = NC_("button", "NO"),           [JOB_ALERT_STOP] = NC_("button", "STOP"),
        [JOB_SNOOZE] = NC_("button", "SNOOZE")};
    if (job == JOB_NONE) return "";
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
    sed_append(v->date, sizeof v->date, "%s ", sed_weekday_short(s, c.weekday));
    sed_format_date(s, c.year, c.month, c.day, !v->has_bar, v->date, sizeof v->date);
    if (v->has_bar) {
        sed_format_time(s, c.hour, c.minute, v->time, sizeof v->time);
        return;
    }
    int hour = s->clock.hour12 ? (c.hour + 11) % 12 + 1 : c.hour;
    sed_append(v->time, sizeof v->time, "%02d:%02d", hour, c.minute);
    if (s->clock.hour12) sed_append(v->am_pm, sizeof v->am_pm, "%s", c.hour < 12 ? "AM" : "PM");
}

// ---- Main ----

static void next_alarm_text(const sed_state *s, int64_t utc, char *buf, size_t size)
{
    int64_t when = sed_alarms_next(s, NULL), snoozed = SED_NEVER;
    for (int i = 0; i < SED_ALERTS; i++)
        if (s->alert[i].state == SED_ALERT_SNOOZED && s->alert[i].until < snoozed) snoozed = s->alert[i].until;
    bool is_snooze = snoozed != SED_NEVER && (when == ALARM_NEVER || snoozed + s->correction <= when * 1000);
    if (is_snooze) when = sed_utc(snoozed + s->correction);
    if (when == ALARM_NEVER) {
        sed_append(buf, size, "%s", _("No alarm set"));
        return;
    }
    sed_civil c = sed_civil_from_seconds(sed_home_local(s, when));
    int32_t days =
        (int32_t)(sed_floor_div(sed_home_local(s, when), 86400) - sed_floor_div(sed_home_local(s, utc), 86400));
    sed_append(buf, size, "%s ", is_snooze ? _("Snoozed") : _("Alarm"));
    if (days < 7) sed_append(buf, size, "%s ", sed_weekday_short(s, c.weekday));
    else {
        sed_format_date(s, c.year, c.month, c.day, false, buf, size);
        sed_append(buf, size, " ");
    }
    sed_format_time(s, c.hour, c.minute, buf, size);
}

static void main_view(const sed_state *s, int64_t utc, sed_view *v)
{
    v->screen = SED_SCREEN_MAIN;
    v->clock_unset = !s->clock_known;
    v->mark_muted = s->device.volume == 0;
    v->mark_stopwatch = s->stopwatch.state == SED_SW_RUNNING;
    for (int i = 0; i < SED_TIMERS; i++) v->mark_timer |= s->timer[i].state == SED_TIMER_RUNNING;
    for (int i = 0; i < SED_ALERTS; i++) v->mark_missed |= s->alert[i].state == SED_ALERT_MISSED;

    const sed_status *t = &s->status;
    if (t->climate_present) {
        int tenths = s->clock.fahrenheit ? t->temp_centi * 9 / 5 + 3200 : t->temp_centi;
        tenths = (tenths + (tenths < 0 ? -5 : 5)) / 10;
        sed_append(v->climate, sizeof v->climate, "%s%d.%d°%c  %d%%", tenths < 0 ? "-" : "",
                   (tenths < 0 ? -tenths : tenths) / 10, (tenths < 0 ? -tenths : tenths) % 10,
                   s->clock.fahrenheit ? 'F' : 'C', t->humidity);
    } else {
        sed_append(v->climate, sizeof v->climate, "--°%c  --%%", s->clock.fahrenheit ? 'F' : 'C');
    }
    if (!s->clock_known) {
        sed_append(v->message, sizeof v->message, "%s", _("The clock is not set. Hold SET for 3 seconds."));
        if (s->alarm_count) sed_append(v->alarm, sizeof v->alarm, "%s", _("Alarms are inactive"));
        return;
    }
    bool dst;
    sed_zone_offset(s->clock.home_zone, s->clock.home_dst, utc, &dst);
    sed_append(v->home, sizeof v->home, "%s", sed_place(s, s->clock.home_zone));
    sed_append(v->dst, sizeof v->dst, "%s", dst ? _("DST ON") : _("DST OFF"));

    int64_t home = sed_home_local(s, utc);
    int64_t there = utc + sed_zone_offset(s->clock.second_zone, s->clock.second_dst, utc, NULL);
    int days = (int)(sed_floor_div(there, 86400) - sed_floor_div(home, 86400));
    sed_civil c = sed_civil_from_seconds(there);
    sed_append(v->second_name, sizeof v->second_name, "%s", sed_place(s, s->clock.second_zone));
    sed_format_time(s, c.hour, c.minute, v->second_time, sizeof v->second_time);
    if (days) sed_append(v->second_time, sizeof v->second_time, " %+d", days);

    next_alarm_text(s, utc, v->alarm, sizeof v->alarm);
    if (s->device.update_interval != SED_UPDATE_1_MIN) {
        char time[16] = "";
        sed_civil h = sed_civil_from_seconds(home);
        sed_format_time(s, h.hour, h.minute, time, sizeof time);
        sed_append(v->as_of, sizeof v->as_of, _("as of %s"), time);
    }
}

// ---- other screens ----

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
        sed_format_date(s, a->year, a->month, a->day, true, buf, size);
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
    v->has_bar = alert || s->nav.mode != SED_MODE_VIEW || s->nav.app != SED_APP_MAIN;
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
    else if (s->nav.app == SED_APP_MAIN) main_view(s, utc, v);
    else if (s->nav.app == SED_APP_ALARMS) alarms_view(s, v);
    else if (s->nav.app == SED_APP_TIMERS) timers_view(s, steady, v);
    else stopwatch_view(s, steady, v);
}
