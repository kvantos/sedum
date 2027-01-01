// The event function: buttons, moments that have come, and what the device has to do next.
#include "internal.h"

#define MAGIC                0x53454431u // "SED1"; change when the layout of the state changes
#define HOLD_MS              1000
#define HOLD_SET_MS          3000
#define REPEAT_FIRST_MS      500
#define REPEAT_MS            150
#define REPEATS_BEFORE_FAST  10
#define IDLE_MS              (2 * 60 * 1000)
#define PARTIALS_BEFORE_FULL 30
#define RESTART_LOOKBACK_S   120 // alarms missed while restarting by itself still ring

enum { UP, WAITING, REPEATING, DONE }; // phases of a button

int64_t sed_utc(int64_t chip_ms) { return sed_floor_div(chip_ms, 1000); }
int64_t sed_steady(const sed_state *s, int64_t chip_ms) { return chip_ms - s->correction; }

void sed_need_redraw(sed_effects *out, sed_redraw kind)
{
    if (kind > out->redraw) out->redraw = kind;
}

void sed_save(sed_effects *out, sed_record r) { out->save |= (uint8_t)(1u << r); }

void sed_init(sed_state *s)
{
    *s = (sed_state){.magic = MAGIC, .ringing = -1};
    sed_zone_find("UTC", &s->clock.home_zone);
    s->clock.second_zone = s->clock.home_zone;
    s->device = (sed_device_settings){.volume = 6, .update_interval = SED_UPDATE_1_MIN, .snooze_minutes = 10};
    static const uint8_t minutes[SED_TIMERS] = {1, 5, 10};
    for (int i = 0; i < SED_TIMERS; i++) s->timer[i].default_s = s->timer[i].length_s = minutes[i] * 60u;
}

bool sed_state_valid(const sed_state *s)
{
    return s->magic == MAGIC && s->alarm_count <= SED_MAX_ALARMS && s->ringing < SED_ALERTS && s->nav.app < SED_APPS &&
           s->nav.timer < SED_TIMERS && s->clock.language < SED_LANGS && s->clock.home_zone < sed_zone_count &&
           s->clock.second_zone < sed_zone_count;
}

int64_t sed_home_local(const sed_state *s, int64_t utc)
{
    return utc + sed_zone_offset(s->clock.home_zone, s->clock.home_dst, utc, NULL);
}

// Steady time does not notice: the correction takes up the whole step.
void sed_clock_set(sed_state *s, int64_t new_utc, sed_effects *out)
{
    s->correction += new_utc * 1000 - s->now;
    s->now = new_utc * 1000;
    s->alarms_checked = new_utc - 1; // alarms in the skipped time stay silent
    out->set_clock = true;
    out->clock_utc = new_utc;
    sed_save(out, SED_REC_TIMERS);
}

// ---- jobs ----

static bool timer_is_fresh(const sed_state *s)
{
    const sed_timer *t = &s->timer[s->nav.timer];
    return t->state == SED_TIMER_READY && t->length_s == t->default_s &&
           s->alert[SED_MAX_ALARMS + s->nav.timer].state == SED_ALERT_NONE;
}

static sed_job view_job(const sed_state *s, sed_button b, bool held)
{
    const sed_nav *n = &s->nav;
    bool calendar = n->app == SED_APP_MAIN && n->look == SED_LOOK_CALENDAR;
    if (calendar && b != SED_BTN_SET) {
        if (held) return JOB_NONE;
        if (b == SED_BTN_FUNCT) return JOB_FACE;
        if (b == SED_BTN_PLUS) return n->month < SED_YEAR_MAX * 12 + 11 ? JOB_NEXT_MONTH : JOB_NONE;
        return n->month > SED_YEAR_MIN * 12 ? JOB_LAST_MONTH : JOB_NONE;
    }
    if (b == SED_BTN_FUNCT) return !held ? JOB_NEXT_APP : n->app == SED_APP_MAIN ? JOB_NONE : JOB_HOME;
    switch (n->app) {
    case SED_APP_MAIN:
        if (b == SED_BTN_SET) return held ? JOB_SETTINGS : calendar ? JOB_NONE : JOB_REFRESH;
        if (held || !s->clock_known) return JOB_NONE;
        if (b == SED_BTN_PLUS) return JOB_CALENDAR;
        return n->look == SED_LOOK_INFO ? JOB_FACE : JOB_INFO;
    case SED_APP_ALARMS:
        if (b == SED_BTN_SET) return held ? JOB_SETTINGS : n->alarm_row < s->alarm_count ? JOB_EDIT : JOB_ADD;
        if (held || s->alarm_count == 0) return JOB_NONE;
        return b == SED_BTN_PLUS ? JOB_UP : JOB_DOWN;
    case SED_APP_TIMERS: {
        bool runs = s->timer[n->timer].state == SED_TIMER_RUNNING;
        if (b == SED_BTN_SET)
            return held ? JOB_SETTINGS : s->timer[n->timer].state == SED_TIMER_READY ? JOB_EDIT : JOB_NONE;
        if (b == SED_BTN_MINUS) return !held ? JOB_NEXT_TIMER : timer_is_fresh(s) ? JOB_NONE : JOB_RESET;
        return held ? JOB_NONE : runs ? JOB_PAUSE : JOB_START;
    }
    default: {
        bool runs = s->stopwatch.state == SED_SW_RUNNING;
        if (b == SED_BTN_PLUS) return held ? JOB_NONE : runs ? JOB_STOP : JOB_START;
        if (b == SED_BTN_SET || s->stopwatch.state == SED_SW_ZERO) return JOB_NONE;
        if (runs) return held ? JOB_NONE : JOB_LAP;
        return held ? JOB_RESET : s->stopwatch.lap_count > SED_ROWS_LAPS ? JOB_OLDER : JOB_NONE;
    }
    }
}

sed_job sed_job_for(const sed_state *s, sed_button b, bool held)
{
    if (s->ringing >= 0) return held ? JOB_NONE : b == SED_BTN_SET ? JOB_ALERT_STOP : JOB_SNOOZE;
    if (s->nav.mode == SED_MODE_VIEW) return view_job(s, b, held);
    if (held) return JOB_NONE;
    static const uint8_t jobs[][SED_BTN_COUNT] = {
        [SED_MODE_LIST] = {JOB_BACK, JOB_UP, JOB_DOWN, JOB_OPEN},
        [SED_MODE_EDIT] = {JOB_BACK, JOB_MORE, JOB_LESS, JOB_OK},
        [SED_MODE_CONFIRM] = {JOB_NO, JOB_NONE, JOB_NONE, JOB_YES},
    };
    sed_job job = (sed_job)jobs[s->nav.mode][b];
    uint8_t fields[MAX_FIELDS];
    if (s->nav.mode == SED_MODE_LIST && (job == JOB_UP || job == JOB_DOWN) && sed_form_fields(s, fields) < 2)
        return JOB_NONE;
    if (s->nav.mode == SED_MODE_EDIT && sed_field_at_limit(s, job == JOB_MORE ? 1 : job == JOB_LESS ? -1 : 0))
        return JOB_NONE;
    return job;
}

bool sed_job_repeats(sed_job job)
{
    return job == JOB_MORE || job == JOB_LESS || job == JOB_UP || job == JOB_DOWN || job == JOB_NEXT_MONTH ||
           job == JOB_LAST_MONTH;
}

static void step_row(uint8_t *row, int count, int direction)
{
    if (count > 0) *row = (uint8_t)((*row + direction + count) % count);
}

static void list_step(sed_state *s, int direction)
{
    uint8_t fields[MAX_FIELDS];
    if (s->nav.mode == SED_MODE_LIST) step_row(&s->nav.row, sed_form_fields(s, fields), direction);
    else step_row(&s->nav.alarm_row, s->alarm_count + (s->alarm_count < SED_MAX_ALARMS), direction);
}

static void go_to(sed_state *s, uint8_t app)
{
    s->nav.app = app;
    s->nav.mode = SED_MODE_VIEW;
    s->nav.message = MSG_NONE;
    s->nav.look = SED_LOOK_FACE;
}

static void go_back(sed_state *s)
{
    sed_nav *n = &s->nav;
    n->message = MSG_NONE;
    if (n->mode == SED_MODE_LIST) n->mode = SED_MODE_VIEW;
    else n->mode = n->edit_from;
}

static void edit_alarm(sed_state *s, bool add)
{
    sed_nav *n = &s->nav;
    n->form = SED_FORM_ALARM;
    n->alarm = n->alarm_row;
    n->row = 0;
    n->draft = add ? (sed_alarm){.enabled = true, .hour = 7, .repeat = SED_ONCE, .weekdays = 0x1F, .month_day = 1}
                   : s->alarm[n->alarm];
    n->mode = SED_MODE_LIST;
    n->edit_from = SED_MODE_LIST;
    if (!add) return;
    n->edit_from = SED_MODE_VIEW; // BACK before the first SET adds nothing
    sed_field_open(s, F_ALARM_TIME);
}

static void do_job(sed_state *s, sed_job job, int64_t steady, int speed, sed_effects *out)
{
    sed_nav *n = &s->nav;
    uint8_t fields[MAX_FIELDS];
    if (job == JOB_NONE) return;
    n->message = MSG_NONE;
    sed_need_redraw(out, SED_REDRAW_PARTIAL);
    switch (job) {
    case JOB_NEXT_APP: go_to(s, (uint8_t)((n->app + 1) % SED_APPS)); break;
    case JOB_HOME: go_to(s, SED_APP_MAIN); break;
    case JOB_REFRESH:
        out->measure_climate = out->measure_battery = true;
        sed_need_redraw(out, SED_REDRAW_FULL);
        break;
    case JOB_INFO: n->look = SED_LOOK_INFO; break;
    case JOB_FACE: n->look = SED_LOOK_FACE; break;
    case JOB_CALENDAR: {
        sed_civil c = sed_civil_from_seconds(sed_home_local(s, sed_utc(s->now)));
        n->look = SED_LOOK_CALENDAR;
        n->month = (int16_t)(c.year * 12 + c.month - 1);
        break;
    }
    case JOB_NEXT_MONTH: n->month++; break;
    case JOB_LAST_MONTH: n->month--; break;
    case JOB_SETTINGS:
        n->look = SED_LOOK_FACE;
        n->form = SED_FORM_SETTINGS;
        n->mode = SED_MODE_LIST;
        n->edit_from = SED_MODE_LIST;
        n->row = 0;
        break;
    case JOB_UP: list_step(s, -1); break;
    case JOB_DOWN: list_step(s, 1); break;
    case JOB_ADD: edit_alarm(s, true); break;
    case JOB_EDIT:
        if (n->app == SED_APP_ALARMS) {
            edit_alarm(s, false);
        } else {
            n->edit_from = SED_MODE_VIEW;
            sed_field_open(s, F_TIMER_LENGTH);
        }
        break;
    case JOB_MORE: sed_field_step(s, 1, speed); break;
    case JOB_LESS: sed_field_step(s, -1, speed); break;
    case JOB_BACK:
    case JOB_NO: go_back(s); break;
    case JOB_YES: sed_field_confirmed(s, out); break;
    case JOB_OPEN:
        if (n->row < sed_form_fields(s, fields)) {
            bool first_setup = fields[n->row] == F_DATE && !s->clock_known; // the time is asked first
            sed_field_open(s, first_setup ? F_TIME : fields[n->row]);
        }
        break;
    case JOB_OK: {
        bool adding = n->form == SED_FORM_ALARM && n->app == SED_APP_ALARMS && n->alarm == s->alarm_count;
        sed_field_ok(s, out);
        if (adding && n->alarm < s->alarm_count) { // the new alarm exists now: show the rest of it
            n->mode = n->edit_from = SED_MODE_LIST;
            n->row = 2;
        }
        break;
    }
    case JOB_ALERT_STOP: sed_alert_stop(s, out); break;
    case JOB_SNOOZE: sed_alert_snooze(s, false, out); break;
    default:
        if (n->app == SED_APP_TIMERS) sed_timer_job(s, job, out);
        else sed_stopwatch_job(s, job, steady);
    }
}

// ---- buttons ----

static void button_down(sed_state *s, sed_button b, int64_t steady, sed_effects *out)
{
    sed_press *p = &s->press[b];
    for (int i = 0; i < SED_ALERTS; i++) {
        if (s->alert[i].state != SED_ALERT_MISSED) continue;
        s->alert[i].state = SED_ALERT_NONE;
        sed_need_redraw(out, SED_REDRAW_PARTIAL);
    }
    p->down = steady;
    p->repeats = 0;
    sed_job job = sed_job_for(s, b, false);
    if (sed_job_for(s, b, true) != JOB_NONE) { // short or held? Known later.
        p->phase = WAITING;
        p->at = steady + (b == SED_BTN_SET ? HOLD_SET_MS : HOLD_MS);
        return;
    }
    p->phase = sed_job_repeats(job) ? REPEATING : DONE;
    p->at = p->phase == REPEATING ? steady + REPEAT_FIRST_MS : SED_NEVER;
    do_job(s, job, steady, 1, out);
}

static void button_up(sed_state *s, sed_button b, int64_t steady, sed_effects *out)
{
    sed_press *p = &s->press[b];
    bool waiting = p->phase == WAITING;
    bool held = steady >= p->at;
    p->phase = UP;
    p->at = SED_NEVER;
    if (waiting) do_job(s, sed_job_for(s, b, held), p->down, 1, out);
}

static void check_held_buttons(sed_state *s, int64_t now, sed_effects *out)
{
    for (int b = 0; b < SED_BTN_COUNT; b++) {
        sed_press *p = &s->press[b];
        if (p->phase == WAITING && p->at <= now) {
            p->phase = DONE;
            p->at = SED_NEVER;
            do_job(s, sed_job_for(s, (sed_button)b, true), p->down, 1, out);
        } else if (p->phase == REPEATING && p->at <= now) {
            sed_job job = sed_job_for(s, (sed_button)b, false);
            if (!sed_job_repeats(job)) { // the screen has changed under the finger
                p->phase = DONE;
                p->at = SED_NEVER;
                continue;
            }
            p->at = now + REPEAT_MS; // one step per drawing, however late
            if (p->repeats < 255) p->repeats++;
            do_job(s, job, now, p->repeats > REPEATS_BEFORE_FAST ? 5 : 1, out);
        }
    }
}

// ---- screen updates ----

bool sed_has_bar(const sed_state *s)
{
    const sed_nav *n = &s->nav;
    return s->ringing >= 0 || n->app != SED_APP_MAIN || n->mode != SED_MODE_VIEW || n->look == SED_LOOK_CALENDAR;
}

static int64_t update_period_s(const sed_state *s)
{
    if (!s->clock_known) return 0;
    if (sed_has_bar(s)) return 60;
    static const int16_t period[SED_UPDATES] = {60, 300, 0};
    return period[s->device.update_interval];
}

// Which second the running time on the screen shows, or -1 if nothing on it runs.
static int64_t shown_second(const sed_state *s, int64_t steady)
{
    const sed_nav *n = &s->nav;
    if (s->ringing >= 0 || n->mode != SED_MODE_VIEW) return -1;
    if (n->app == SED_APP_STOPWATCH && s->stopwatch.state == SED_SW_RUNNING)
        return sed_stopwatch_time(&s->stopwatch, steady) / 1000;
    if (n->app == SED_APP_TIMERS && s->timer[n->timer].state == SED_TIMER_RUNNING)
        return (sed_timer_left(&s->timer[n->timer], steady) + 999) / 1000;
    return -1;
}

static int64_t next_second(const sed_state *s, int64_t steady)
{
    if (shown_second(s, steady) < 0) return SED_NEVER;
    if (s->nav.app == SED_APP_STOPWATCH) return steady + 1000 - sed_stopwatch_time(&s->stopwatch, steady) % 1000;
    return steady + (sed_timer_left(&s->timer[s->nav.timer], steady) + 999) % 1000 + 1;
}

static int64_t idle_end(const sed_state *s)
{
    const sed_nav *n = &s->nav;
    if (s->ringing >= 0) return SED_NEVER;
    if (n->mode == SED_MODE_VIEW) {
        if (n->app == SED_APP_MAIN && n->look == SED_LOOK_FACE) return SED_NEVER;
        if (n->app == SED_APP_STOPWATCH && s->stopwatch.state == SED_SW_RUNNING) return SED_NEVER;
    }
    return n->idle_since + IDLE_MS;
}

static void check_idle(sed_state *s, int64_t now, sed_effects *out)
{
    if (idle_end(s) > now) return;
    if (s->nav.mode != SED_MODE_VIEW) s->nav.mode = SED_MODE_VIEW; // drops the unsaved value
    else go_to(s, SED_APP_MAIN);
    s->nav.idle_since = now;
    sed_need_redraw(out, SED_REDRAW_PARTIAL);
}

static bool check_screen(sed_state *s, int64_t now, sed_effects *out)
{
    int64_t period = update_period_s(s), utc = sed_utc(s->now);
    bool minute = period && sed_floor_div(utc, period) != sed_floor_div(s->status.drawn_at, period);
    if (minute) {
        out->measure_battery = true;
        out->measure_climate |= s->nav.app == SED_APP_MAIN;
        sed_need_redraw(out, SED_REDRAW_PARTIAL);
    }
    if (shown_second(s, now) != shown_second(s, s->drawn_steady)) sed_need_redraw(out, SED_REDRAW_PARTIAL);
    return minute;
}

static int64_t earliest(int64_t a, int64_t b) { return a < b ? a : b; }

int64_t sed_next_alert(const sed_state *s)
{
    int64_t t = SED_NEVER;
    for (int i = 0; i < SED_TIMERS; i++)
        if (s->timer[i].state == SED_TIMER_RUNNING) t = earliest(t, s->timer[i].end);
    for (int i = 0; i < SED_ALERTS; i++)
        if (s->alert[i].state == SED_ALERT_SNOOZED) t = earliest(t, s->alert[i].until);
    if (t != SED_NEVER) t += s->correction;
    int64_t alarm = sed_alarms_next(s, NULL);
    return alarm == ALARM_NEVER ? t : earliest(t, alarm * 1000);
}

static void plan_next(const sed_state *s, int64_t now, sed_effects *out)
{
    int64_t t = earliest(sed_alerts_next(s), earliest(idle_end(s), next_second(s, now)));
    bool pressed = false;
    for (int b = 0; b < SED_BTN_COUNT; b++) {
        if (s->press[b].phase == UP) continue;
        pressed = true;
        t = earliest(t, s->press[b].at);
    }
    if (t != SED_NEVER) t += s->correction; // from steady to chip time
    t = earliest(t, sed_next_alert(s));
    int64_t period = update_period_s(s);
    if (period) t = earliest(t, (sed_floor_div(sed_utc(s->now), period) + 1) * period * 1000);
    out->next_wake = t;
    out->sleep = pressed || s->ringing >= 0             ? SED_SLEEP_AWAKE
                 : s->stopwatch.state == SED_SW_RUNNING ? SED_SLEEP_LIGHT
                                                        : SED_SLEEP_DEEP;
}

// ---- events ----

static void start(sed_state *s, const sed_event *e, sed_effects *out)
{
    s->now = e->at;
    s->clock_known = e->u.start.clock_known;
    if (!s->clock_known) {
        s->correction = 0;
        for (int i = 0; i < SED_TIMERS; i++) // nobody knows how long a running timer has run
            if (s->timer[i].state == SED_TIMER_RUNNING) s->timer[i].state = SED_TIMER_READY;
        for (int i = 0; i < SED_ALERTS; i++) s->alert[i] = (sed_alert){0};
    }
    int64_t utc = sed_utc(s->now);
    if (!e->u.start.unexpected) s->alarms_checked = utc;
    else if (s->alarms_checked < utc - RESTART_LOOKBACK_S) s->alarms_checked = utc - RESTART_LOOKBACK_S;
    if (s->alarms_checked > utc) s->alarms_checked = utc;
    for (int i = 0; i < SED_ALERTS; i++)
        if (s->alert[i].state == SED_ALERT_RINGING) s->alert[i].state = SED_ALERT_WAITING;
    s->ringing = -1;
    s->stopwatch = (sed_stopwatch){0};
    for (int b = 0; b < SED_BTN_COUNT; b++) s->press[b] = (sed_press){.at = SED_NEVER};
    s->nav = (sed_nav){.idle_since = sed_steady(s, s->now)};
    out->measure_climate = out->measure_battery = true;
    sed_need_redraw(out, SED_REDRAW_FULL);
}

void sed_handle(sed_state *s, const sed_event *e, sed_effects *out)
{
    *out = (sed_effects){0};
    if (e->at > s->now) s->now = e->at;
    uint8_t app = s->nav.app;
    switch (e->type) {
    case SED_EV_START: start(s, e, out); break;
    case SED_EV_BUTTON: {
        // The moment of the press counts, even if something later was handled first.
        int64_t steady = sed_steady(s, e->at);
        s->nav.idle_since = steady;
        if (e->u.button.down) button_down(s, e->u.button.id, steady, out);
        else button_up(s, e->u.button.id, steady, out);
        break;
    }
    case SED_EV_CLIMATE:
        s->status.climate_present = e->u.climate.present;
        s->status.temp_centi = e->u.climate.temp_centi;
        s->status.humidity = e->u.climate.humidity;
        break;
    case SED_EV_BATTERY:
        s->status.battery_present = e->u.battery.present;
        s->status.battery = e->u.battery.percent > 100 ? 100 : e->u.battery.percent;
        break;
    case SED_EV_RADIO:
        if (s->status.wifi != e->u.radio.wifi || s->status.bluetooth != e->u.radio.bluetooth)
            sed_need_redraw(out, SED_REDRAW_PARTIAL);
        s->status.wifi = e->u.radio.wifi;
        s->status.bluetooth = e->u.radio.bluetooth;
        break;
    case SED_EV_TIME: break;
    }

    int64_t now = sed_steady(s, s->now);
    sed_timers_check(s, out);
    sed_alarms_check(s, out);
    sed_alerts_check(s, out);
    check_held_buttons(s, now, out);
    check_idle(s, now, out);
    bool calm = check_screen(s, now, out) || app != s->nav.app;

    if (out->redraw == SED_REDRAW_PARTIAL && ++s->partials >= PARTIALS_BEFORE_FULL && calm && s->ringing < 0)
        out->redraw = SED_REDRAW_FULL; // clears ghosting, at a moment when the longer flash does not disturb
    else if (s->partials > 200) s->partials = 200;
    if (out->redraw != SED_REDRAW_NONE) {
        if (out->redraw == SED_REDRAW_FULL) s->partials = 0;
        s->status.drawn_at = sed_utc(s->now);
        s->drawn_steady = now;
    }
    plan_next(s, now, out);
}
