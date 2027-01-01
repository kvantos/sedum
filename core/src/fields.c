// Settings and alarm editing: one list of fields and one way to edit them, shared by all apps.
#include <stdio.h>
#include <string.h>

#include "internal.h"
#include "sedum/city.h"

#define MAX_VOLUME   10
#define DEFAULT_YEAR 2027 // shown while the clock has never been set

static int wrap(int value, int step, int min, int max)
{
    int n = max - min + 1;
    return min + ((value - min + step) % n + n) % n;
}

// Which of year, month, day is edited first, second and third: the order of the text.
static int date_part(const sed_state *s, int part)
{
    char text[64] = "";
    date_parts parts;
    sed_format_date(s, DEFAULT_YEAR, 1, 1, DATE_YEAR, text, sizeof text, &parts);
    return parts.order[part];
}

int sed_weekday_at(const sed_state *s, int column) { return s->clock.week_from_sunday ? (column + 6) % 7 : column; }

static bool is_date(uint8_t f) { return f == F_DATE || f == F_ALARM_DATE; }
static bool is_zone(uint8_t f) { return f == F_HOME || f == F_SECOND; }
static bool is_length(uint8_t f) { return f >= F_TIMER_1 && f <= F_TIMER_LENGTH; }
static bool is_clock(uint8_t f) { return f == F_TIME || f == F_ALARM_TIME; }

// Places are offered in the alphabetical order of the chosen language.
static uint16_t zone_chosen(const sed_state *s)
{
    return sed_city_order[s->clock.language][sed_region_first[s->nav.value[0]] + s->nav.value[1]];
}

static int parts(const sed_state *s, uint8_t f)
{
    if (is_clock(f)) return 2;
    if (is_date(f) || is_length(f)) return 3;
    if (f == F_ALARM_DAYS) return 7;
    if (is_zone(f)) return sed_region_first[s->nav.value[0] + 1] - sed_region_first[s->nav.value[0]] > 1 ? 2 : 1;
    return 1;
}

int sed_form_fields(const sed_state *s, uint8_t fields[MAX_FIELDS])
{
    static const uint8_t main_fields[] = {F_TIME,        F_DATE,        F_HOME,       F_SECOND,   F_HOUR_FORMAT,
                                          F_TEMPERATURE, F_DATE_FORMAT, F_WEEK_START, F_LANGUAGE, F_FACE,
                                          F_TURNED,      F_VOLUME,      F_INTERVAL,   F_POWER_OFF};
    static const uint8_t timer_fields[] = {F_TIMER_1, F_TIMER_2, F_TIMER_3};
    _Static_assert(COUNT(main_fields) <= MAX_FIELDS, "too many fields");
    int n = 0;
    if (s->nav.form == SED_FORM_ALARM) {
        fields[n++] = F_ALARM_ON;
        fields[n++] = F_ALARM_TIME;
        fields[n++] = F_ALARM_REPEAT;
        if (s->nav.draft.repeat == SED_WEEKDAYS) fields[n++] = F_ALARM_DAYS;
        if (s->nav.draft.repeat == SED_ON_DATE) fields[n++] = F_ALARM_DATE;
        if (s->nav.draft.repeat == SED_MONTHLY) fields[n++] = F_ALARM_MONTH_DAY;
        fields[n++] = F_ALARM_DELETE;
    } else if (s->nav.app == SED_APP_MAIN) {
        memcpy(fields, main_fields, sizeof main_fields);
        n = COUNT(main_fields);
    } else if (s->nav.app == SED_APP_ALARMS) {
        fields[n++] = F_SNOOZE;
    } else if (s->nav.app == SED_APP_TIMERS) {
        memcpy(fields, timer_fields, sizeof timer_fields);
        n = COUNT(timer_fields);
    }
    return n;
}

static uint32_t *length_of(sed_state *s, uint8_t f)
{
    return f == F_TIMER_LENGTH ? &s->timer[s->nav.timer].length_s : &s->timer[f - F_TIMER_1].default_s;
}

void sed_field_open(sed_state *s, uint8_t f)
{
    sed_nav *n = &s->nav;
    int32_t *v = n->value;
    n->field = f;
    n->part = 0;
    n->message = MSG_NONE;
    if (f == F_POWER_OFF || f == F_ALARM_DELETE) {
        n->mode = SED_MODE_CONFIRM;
        return;
    }
    n->mode = SED_MODE_EDIT;
    sed_civil now = sed_civil_from_seconds(sed_home_local(s, sed_utc(s->now)));
    if (!s->clock_known && now.year < DEFAULT_YEAR) now = (sed_civil){DEFAULT_YEAR, 1, 1, 12, 0, 0, 0};
    switch (f) {
    case F_TIME: v[0] = now.hour, v[1] = now.minute; break;
    case F_DATE: v[0] = now.year, v[1] = now.month, v[2] = now.day; break;
    case F_HOME:
    case F_SECOND: {
        uint16_t z = f == F_HOME ? s->clock.home_zone : s->clock.second_zone;
        v[0] = sed_zones[z].region;
        for (v[1] = 0; zone_chosen(s) != z;) v[1]++;
        break;
    }
    case F_HOUR_FORMAT: v[0] = s->clock.hour12; break;
    case F_TEMPERATURE: v[0] = s->clock.fahrenheit; break;
    case F_DATE_FORMAT: v[0] = s->clock.date_format; break;
    case F_FACE: v[0] = s->clock.face; break;
    case F_TURNED: v[0] = s->device.turned; break;
    case F_WEEK_START: v[0] = s->clock.week_from_sunday; break;
    case F_LANGUAGE: v[0] = s->clock.language; break;
    case F_VOLUME: v[0] = s->device.volume; break;
    case F_INTERVAL: v[0] = s->device.update_interval; break;
    case F_SNOOZE: v[0] = s->device.snooze_minutes; break;
    case F_ALARM_ON: v[0] = n->draft.enabled; break;
    case F_ALARM_TIME: v[0] = n->draft.hour, v[1] = n->draft.minute; break;
    case F_ALARM_REPEAT: v[0] = n->draft.repeat; break;
    case F_ALARM_DAYS:
        for (int i = 0; i < 7; i++) v[i] = n->draft.weekdays >> sed_weekday_at(s, i) & 1;
        break;
    case F_ALARM_DATE: v[0] = n->draft.year, v[1] = n->draft.month, v[2] = n->draft.day; break;
    case F_ALARM_MONTH_DAY: v[0] = n->draft.month_day; break;
    default: {
        uint32_t t = *length_of(s, f);
        v[0] = (int32_t)(t / 3600), v[1] = (int32_t)(t / 60 % 60), v[2] = (int32_t)(t % 60);
    }
    }
}

bool sed_field_at_limit(const sed_state *s, int direction)
{
    return s->nav.field == F_VOLUME &&
           ((direction < 0 && s->nav.value[0] <= 0) || (direction > 0 && s->nav.value[0] >= MAX_VOLUME));
}

void sed_field_step(sed_state *s, int direction, int speed)
{
    sed_nav *n = &s->nav;
    int32_t *v = n->value;
    uint8_t f = n->field;
    int p = n->part, step = direction * speed;
    if (is_clock(f)) {
        v[p] = wrap(v[p], p ? step : direction, 0, p ? 59 : 23);
    } else if (is_length(f)) {
        v[p] = wrap(v[p], step, 0, p ? 59 : 99);
    } else if (is_date(f)) {
        int c = date_part(s, p);
        if (c == 0) v[0] = wrap(v[0], direction, SED_YEAR_MIN, SED_YEAR_MAX);
        if (c == 1) v[1] = wrap(v[1], direction, 1, 12);
        int last = sed_days_in_month(v[0], v[1]);
        if (c == 2) v[2] = wrap(v[2], direction, 1, last);
        if (v[2] > last) v[2] = last;
    } else if (is_zone(f)) {
        if (p == 0) v[0] = wrap(v[0], direction, 0, sed_region_count - 1), v[1] = 0;
        else v[1] = wrap(v[1], step, 0, sed_region_first[v[0] + 1] - sed_region_first[v[0]] - 1);
    } else {
        switch (f) {
        case F_DATE_FORMAT: v[0] = wrap(v[0], direction, 0, SED_DATE_FORMATS - 1); break;
        case F_FACE: v[0] = wrap(v[0], direction, 0, SED_FACES - 1); break;
        case F_TURNED: v[0] = wrap(v[0], direction, 0, 3); break;
        case F_LANGUAGE: v[0] = wrap(v[0], direction, 0, SED_LANGS - 1); break;
        case F_INTERVAL: v[0] = wrap(v[0], direction, 0, SED_UPDATES - 1); break;
        case F_ALARM_REPEAT: v[0] = wrap(v[0], direction, 0, SED_REPEATS - 1); break;
        case F_SNOOZE: v[0] = wrap(v[0], direction, 1, 30); break;
        case F_ALARM_MONTH_DAY: v[0] = wrap(v[0], direction, 1, 31); break;
        case F_VOLUME: // stops at the ends, so that holding − is a sure way to mute
            v[0] += direction;
            v[0] = v[0] < 0 ? 0 : v[0] > MAX_VOLUME ? MAX_VOLUME : v[0];
            break;
        default: v[p] = !v[p];
        }
    }
}

// ---- saving ----

static bool in_past(const sed_state *s, const sed_alarm *a)
{
    return s->clock_known && a->enabled && a->repeat == SED_ON_DATE &&
           sed_alarm_next(s, a, sed_utc(s->now)) == ALARM_NEVER;
}

static void save_alarm(sed_state *s, const sed_alarm *a, sed_effects *out)
{
    sed_nav *n = &s->nav;
    sed_alarms_check(s, out); // what was due until now follows the old values
    if (n->alarm == s->alarm_count) {
        s->alarm_count++;
        n->alarm_row = n->alarm;
    }
    n->draft = *a;
    s->alarm[n->alarm] = *a;
    sed_alert_remove(s, n->alarm, out);
    sed_save(out, SED_REC_ALARMS);
}

// Returns the field to edit next, or -1 to go back to the list.
static int save_alarm_field(sed_state *s, uint8_t f, sed_effects *out)
{
    sed_nav *n = &s->nav;
    const int32_t *v = n->value;
    sed_alarm a = n->draft;
    int then = -1;
    switch (f) {
    case F_ALARM_ON: a.enabled = v[0]; break;
    case F_ALARM_TIME: a.hour = (uint8_t)v[0], a.minute = (uint8_t)v[1]; break;
    case F_ALARM_MONTH_DAY: a.month_day = (uint8_t)v[0]; break;
    case F_ALARM_DATE: a.year = (uint16_t)v[0], a.month = (uint8_t)v[1], a.day = (uint8_t)v[2]; break;
    case F_ALARM_DAYS:
        a.weekdays = 0;
        for (int i = 0; i < 7; i++) a.weekdays |= (uint8_t)(v[i] << sed_weekday_at(s, i));
        if (!a.weekdays) {
            n->message = MSG_NO_DAY;
            return f;
        }
        break;
    default:
        a.repeat = (uint8_t)v[0];
        if (a.repeat == SED_WEEKDAYS) then = F_ALARM_DAYS;
        if (a.repeat == SED_MONTHLY) then = F_ALARM_MONTH_DAY;
        if (a.repeat == SED_ON_DATE) {
            then = F_ALARM_DATE;
            // Start from the first day on which it can still ring.
            sed_alarm once = a;
            once.repeat = SED_ONCE;
            sed_civil c = sed_civil_from_seconds(sed_home_local(s, sed_alarm_next(s, &once, sed_utc(s->now))));
            if (!s->clock_known) c = (sed_civil){.year = DEFAULT_YEAR, .month = 1, .day = 1};
            if (in_past(s, &a) || !a.year) a.year = (uint16_t)c.year, a.month = c.month, a.day = c.day;
        }
    }
    if (in_past(s, &a)) {
        n->message = MSG_PAST;
        return f;
    }
    save_alarm(s, &a, out);
    return then;
}

static void save_time(sed_state *s, int64_t local, sed_effects *out)
{
    sed_clock_set(s, sed_local_to_utc(s->clock.home_zone, s->clock.home_dst, local), out);
}

// A count of seconds that fits an editing value.
#define MARK_RANGE 1000000
static int32_t seconds_mark(const sed_state *s) { return (int32_t)(sed_utc(s->now) % MARK_RANGE); }

static int save_field(sed_state *s, sed_effects *out)
{
    int32_t passed = 0;
    sed_nav *n = &s->nav;
    const int32_t *v = n->value;
    uint8_t f = n->field;
    if (f >= F_ALARM_ON) return save_alarm_field(s, f, out);
    if (is_length(f)) {
        uint32_t t = (uint32_t)(v[0] * 3600 + v[1] * 60 + v[2]);
        if (t == 0) t = 1;
        *length_of(s, f) = t;
        if (f != F_TIMER_LENGTH && s->timer[f - F_TIMER_1].state == SED_TIMER_READY)
            s->timer[f - F_TIMER_1].length_s = t;
        sed_save(out, SED_REC_TIMERS);
        return -1;
    }
    int64_t local = sed_home_local(s, sed_utc(s->now));
    sed_civil c = sed_civil_from_seconds(local);
    switch (f) {
    case F_TIME:
        if (!s->clock_known) { // a clock without its date is not set yet: keep the time until the date is known
            n->value[3] = v[0], n->value[4] = v[1], n->value[5] = seconds_mark(s);
            return F_DATE;
        }
        c.hour = (uint8_t)v[0], c.minute = (uint8_t)v[1], c.second = 0;
        save_time(s, sed_seconds_from_civil(&c), out);
        return -1;
    case F_DATE:
        if (!s->clock_known) {
            c.hour = (uint8_t)v[3], c.minute = (uint8_t)v[4], c.second = 0;
            passed = (seconds_mark(s) - v[5] + MARK_RANGE) % MARK_RANGE;
        }
        c.year = v[0], c.month = (uint8_t)v[1], c.day = (uint8_t)v[2];
        s->clock_known = true;
        save_time(s, sed_seconds_from_civil(&c) + passed, out);
        return -1;
    case F_HOME: s->clock.home_zone = zone_chosen(s); break;
    case F_SECOND: s->clock.second_zone = zone_chosen(s); break;
    case F_HOUR_FORMAT: s->clock.hour12 = v[0]; break;
    case F_TEMPERATURE: s->clock.fahrenheit = v[0]; break;
    case F_DATE_FORMAT: s->clock.date_format = (uint8_t)v[0]; break;
    case F_FACE: s->clock.face = (uint8_t)v[0]; break;
    case F_WEEK_START: s->clock.week_from_sunday = v[0]; break;
    case F_LANGUAGE: s->clock.language = (uint8_t)v[0]; break;
    case F_TURNED:
        s->device.turned = (uint8_t)v[0];
        sed_need_redraw(out, SED_REDRAW_FULL);
        break;
    case F_VOLUME: s->device.volume = (uint8_t)v[0]; break;
    case F_INTERVAL: s->device.update_interval = (uint8_t)v[0]; break;
    default: s->device.snooze_minutes = (uint8_t)v[0];
    }
    sed_save(out, f >= F_VOLUME ? SED_REC_DEVICE : SED_REC_CLOCK);
    return -1;
}

void sed_field_ok(sed_state *s, sed_effects *out)
{
    sed_nav *n = &s->nav;
    if (n->part + 1 < parts(s, n->field)) {
        n->part++;
        return;
    }
    uint8_t saved = n->field;
    int then = save_field(s, out);
    if (then == saved) { // refused: stay, with the message
        n->part = 0;
        return;
    }
    if (then >= 0) {
        sed_field_open(s, (uint8_t)then);
        return;
    }
    n->mode = n->edit_from;
    if (n->mode != SED_MODE_LIST) return;
    // Continue with the field after the saved one.
    uint8_t fields[MAX_FIELDS];
    int count = sed_form_fields(s, fields);
    for (int i = 0; i < count; i++)
        if (fields[i] == saved) n->row = (uint8_t)(i + 1 < count ? i + 1 : i);
}

void sed_field_confirmed(sed_state *s, sed_effects *out)
{
    sed_nav *n = &s->nav;
    if (n->field == F_ALARM_DELETE) {
        sed_alert_remove(s, n->alarm, out);
        for (int i = n->alarm; i + 1 < s->alarm_count; i++) {
            s->alarm[i] = s->alarm[i + 1];
            s->alert[i] = s->alert[i + 1];
        }
        s->alarm_count--;
        s->alarm[s->alarm_count] = (sed_alarm){0};
        s->alert[s->alarm_count] = (sed_alert){0};
        if (n->alarm_row > s->alarm_count) n->alarm_row = s->alarm_count;
        n->mode = SED_MODE_VIEW;
        sed_save(out, SED_REC_ALARMS);
        return;
    }
    for (int i = 0; i < SED_TIMERS; i++) s->timer[i].state = SED_TIMER_READY;
    for (int i = 0; i < SED_ALERTS; i++) s->alert[i] = (sed_alert){0};
    s->stopwatch = (sed_stopwatch){0};
    n->app = SED_APP_MAIN;
    n->mode = SED_MODE_VIEW;
    sed_save(out, SED_REC_TIMERS);
    out->power_off = true;
}

// ---- text ----

const char *sed_field_name(const sed_state *s, uint8_t f)
{
    static const char *const names[] = {[F_TIME] = N_("Time"),           [F_DATE] = N_("Date"),
                                        [F_HOME] = N_("Home"),           [F_SECOND] = N_("2nd zone"),
                                        [F_HOUR_FORMAT] = N_("Hours"),   [F_TEMPERATURE] = N_("Degrees"),
                                        [F_DATE_FORMAT] = N_("Date as"), [F_WEEK_START] = N_("Week from"),
                                        [F_FACE] = N_("Clock face"),     [F_TURNED] = N_("Rotation"),
                                        [F_LANGUAGE] = N_("Language"),   [F_VOLUME] = N_("Volume"),
                                        [F_INTERVAL] = N_("Update"),     [F_POWER_OFF] = N_("Power off"),
                                        [F_SNOOZE] = N_("Snooze"),       [F_TIMER_1] = N_("Timer 1"),
                                        [F_TIMER_2] = N_("Timer 2"),     [F_TIMER_3] = N_("Timer 3"),
                                        [F_TIMER_LENGTH] = N_("Length"), [F_ALARM_ON] = N_("Alarm"),
                                        [F_ALARM_TIME] = N_("Time"),     [F_ALARM_REPEAT] = N_("Repeat"),
                                        [F_ALARM_DAYS] = N_("Days"),     [F_ALARM_DATE] = N_("Date"),
                                        [F_ALARM_MONTH_DAY] = N_("Day"), [F_ALARM_DELETE] = N_("Delete")};
    return _(names[f]);
}

static const char *repeat_name(const sed_state *s, int repeat)
{
    static const char *const names[] = {N_("Once"), N_("Daily"), N_("Weekdays"), N_("On a date"), N_("Monthly")};
    return _(names[repeat]);
}

static void days_text(const sed_state *s, uint8_t days, char *buf, size_t size)
{
    buf[0] = 0;
    for (int i = 0; i < 7; i++) {
        int d = sed_weekday_at(s, i);
        if (days >> d & 1) sed_append(buf, size, "%s%s", buf[0] ? " " : "", sed_weekday_short(s, d));
    }
}

// One-part values, shown the same way in the list and while editing.
static void choice_text(const sed_state *s, uint8_t f, int v, char *buf, size_t size)
{
    buf[0] = 0;
    switch (f) {
    case F_HOUR_FORMAT: sed_append(buf, size, "%s", v ? "12" : "24"); break;
    case F_TEMPERATURE: sed_append(buf, size, "%s", v ? "°F" : "°C"); break;
    case F_DATE_FORMAT: {
        sed_state as = *s;
        as.clock.date_format = (uint8_t)v;
        sed_format_date(&as, 2027, 12, 31, DATE_YEAR, buf, size, NULL);
        break;
    }
    case F_TURNED: sed_append(buf, size, "%d°", (int)v * 90); break;
    case F_FACE: {
        static const char *const faces[] = {N_("Digital"), N_("Hands, 12 h"), N_("Hands, 24 h"), N_("One hand, 12 h"),
                                            N_("One hand, 24 h")};
        sed_append(buf, size, "%s", _(faces[v]));
        break;
    }
    case F_WEEK_START: sed_append(buf, size, "%s", sed_weekday_short(s, v ? 6 : 0)); break;
    case F_LANGUAGE: sed_append(buf, size, "%s", sed_language_name((uint8_t)v)); break;
    case F_VOLUME:
        if (v) sed_append(buf, size, "%d", v);
        else sed_append(buf, size, "%s", _("Muted"));
        break;
    case F_INTERVAL:
        if (v == SED_UPDATE_MANUAL) sed_append(buf, size, "%s", _("By hand"));
        else sed_append(buf, size, _("%d min"), v == SED_UPDATE_1_MIN ? 1 : 5);
        break;
    case F_SNOOZE: sed_append(buf, size, _("%d min"), v); break;
    case F_ALARM_ON: sed_append(buf, size, "%s", v ? C_("alarm", "On") : C_("alarm", "Off")); break;
    case F_ALARM_REPEAT: sed_append(buf, size, "%s", repeat_name(s, v)); break;
    case F_ALARM_MONTH_DAY: sed_append(buf, size, "%d", v); break;
    default: break;
    }
}

void sed_field_text(const sed_state *s, uint8_t f, char *buf, size_t size)
{
    const sed_alarm *a = &s->nav.draft;
    sed_civil now = sed_civil_from_seconds(sed_home_local(s, sed_utc(s->now)));
    buf[0] = 0;
    switch (f) {
    case F_TIME:
        if (s->clock_known) sed_format_time(s, now.hour, now.minute, buf, size);
        else sed_append(buf, size, "--:--");
        break;
    case F_DATE:
        if (s->clock_known) sed_format_date(s, now.year, now.month, now.day, DATE_YEAR, buf, size, NULL);
        else sed_append(buf, size, "----");
        break;
    case F_HOME: sed_append(buf, size, "%s", sed_place(s, s->clock.home_zone)); break;
    case F_SECOND: sed_append(buf, size, "%s", sed_place(s, s->clock.second_zone)); break;
    case F_HOUR_FORMAT: choice_text(s, f, s->clock.hour12, buf, size); break;
    case F_TEMPERATURE: choice_text(s, f, s->clock.fahrenheit, buf, size); break;
    case F_TURNED: choice_text(s, f, s->device.turned, buf, size); break;
    case F_FACE: choice_text(s, f, s->clock.face, buf, size); break;
    case F_DATE_FORMAT: choice_text(s, f, s->clock.date_format, buf, size); break;
    case F_WEEK_START: choice_text(s, f, s->clock.week_from_sunday, buf, size); break;
    case F_LANGUAGE: choice_text(s, f, s->clock.language, buf, size); break;
    case F_VOLUME: choice_text(s, f, s->device.volume, buf, size); break;
    case F_INTERVAL: choice_text(s, f, s->device.update_interval, buf, size); break;
    case F_SNOOZE: choice_text(s, f, s->device.snooze_minutes, buf, size); break;
    case F_ALARM_ON: choice_text(s, f, a->enabled, buf, size); break;
    case F_ALARM_TIME: sed_format_time(s, a->hour, a->minute, buf, size); break;
    case F_ALARM_REPEAT: choice_text(s, f, a->repeat, buf, size); break;
    case F_ALARM_DAYS: days_text(s, a->weekdays, buf, size); break;
    case F_ALARM_DATE: sed_format_date(s, a->year, a->month, a->day, DATE_YEAR, buf, size, NULL); break;
    case F_ALARM_MONTH_DAY: choice_text(s, f, a->month_day, buf, size); break;
    case F_POWER_OFF:
    case F_ALARM_DELETE: break;
    default: {
        uint32_t t = f == F_TIMER_LENGTH ? s->timer[s->nav.timer].length_s : s->timer[f - F_TIMER_1].default_s;
        sed_append(buf, size, "%02u:%02u:%02u", (unsigned)(t / 3600), (unsigned)(t / 60 % 60), (unsigned)(t % 60));
    }
    }
}

static void zone_view(const sed_state *s, sed_view *v)
{
    const sed_nav *n = &s->nav;
    uint16_t zone = zone_chosen(s);
    sed_append(v->value, sizeof v->value, "%s", n->part ? sed_place(s, zone) : _(sed_regions[n->value[0]]));
    if (n->part || parts(s, n->field) == 1) {
        int64_t utc = sed_utc(s->now);
        int32_t offset = sed_zone_offset(zone, SED_DST_AUTO, utc, NULL);
        int minutes = (offset < 0 ? -offset : offset) / 60;
        sed_append(v->message, sizeof v->message, "UTC%c%02d:%02d", offset < 0 ? '-' : '+', minutes / 60, minutes % 60);
        if (s->clock_known) {
            sed_civil c = sed_civil_from_seconds(utc + offset);
            char time[16] = "";
            sed_format_time(s, c.hour, c.minute, time, sizeof time);
            sed_append(v->message, sizeof v->message, "   %s", time);
        }
    }
    v->mark_length = (uint8_t)strlen(v->value);
}

void sed_field_view(const sed_state *s, sed_view *v)
{
    const sed_nav *n = &s->nav;
    const int32_t *e = n->value;
    uint8_t f = n->field;
    size_t size = sizeof v->value;
    sed_append(v->title, sizeof v->title, "%s", sed_field_name(s, f));
    if (is_zone(f)) {
        zone_view(s, v);
    } else if (is_clock(f)) {
        sed_format_time(s, e[0], e[1], v->value, size);
        v->mark_from = n->part ? 3 : 0;
        v->mark_length = 2;
    } else if (is_length(f)) {
        sed_append(v->value, size, "%02d:%02d:%02d", (int)e[0], (int)e[1], (int)e[2]);
        v->mark_from = (uint8_t)(n->part * 3);
        v->mark_length = 2;
    } else if (is_date(f)) {
        date_parts where;
        sed_format_date(s, e[0], e[1], e[2], DATE_YEAR, v->value, size, &where);
        v->mark_from = where.from[n->part];
        v->mark_length = where.length[n->part];
        int day = sed_weekday(sed_days_from_date(e[0], e[1], e[2]));
        sed_append(v->message, sizeof v->message, "%s", sed_weekday_short(s, day));
    } else if (f == F_ALARM_DAYS) {
        int d = sed_weekday_at(s, n->part);
        sed_append(v->value, size, "%s ", sed_weekday_short(s, d));
        v->mark_from = (uint8_t)strlen(v->value);
        sed_append(v->value, size, "%s", e[n->part] ? C_("day", "Yes") : C_("day", "No"));
        v->mark_length = (uint8_t)(strlen(v->value) - v->mark_from);
        uint8_t days = 0;
        for (int i = 0; i < 7; i++) days |= (uint8_t)(e[i] << sed_weekday_at(s, i));
        days_text(s, days, v->message, sizeof v->message);
    } else {
        choice_text(s, f, e[0], v->value, size);
        v->mark_length = (uint8_t)strlen(v->value);
        if (f == F_ALARM_MONTH_DAY && e[0] > 28)
            sed_append(v->message, sizeof v->message, "%s", _("In shorter months: on the last day"));
    }
    if (n->message == MSG_PAST) snprintf(v->message, sizeof v->message, "%s", _("This moment has passed"));
    if (n->message == MSG_NO_DAY) snprintf(v->message, sizeof v->message, "%s", _("Choose at least one day"));
}
