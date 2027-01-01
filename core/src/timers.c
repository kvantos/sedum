#include "internal.h"

int64_t sed_timer_left(const sed_timer *t, int64_t steady)
{
    if (t->state == SED_TIMER_READY) return (int64_t)t->length_s * 1000;
    int64_t left = t->state == SED_TIMER_PAUSED ? t->remaining : t->end - steady;
    return left > 0 ? left : 0;
}

void sed_timers_check(sed_state *s, sed_effects *out)
{
    int64_t now = sed_steady(s, s->now);
    for (int i = 0; i < SED_TIMERS; i++) {
        sed_timer *t = &s->timer[i];
        if (t->state != SED_TIMER_RUNNING || t->end > now) continue;
        t->state = SED_TIMER_READY;
        sed_alert_raise(s, SED_MAX_ALARMS + i, t->end);
        sed_save(out, SED_REC_TIMERS);
    }
}

void sed_timer_job(sed_state *s, sed_job job, sed_effects *out)
{
    int64_t now = sed_steady(s, s->now);
    sed_timer *t = &s->timer[s->nav.timer];
    switch (job) {
    case JOB_START:
        t->end = now + sed_timer_left(t, now);
        t->state = SED_TIMER_RUNNING;
        // Starting again answers an alert of the last run that is still snoozed.
        sed_alert_remove(s, SED_MAX_ALARMS + s->nav.timer, out);
        break;
    case JOB_PAUSE:
        t->remaining = sed_timer_left(t, now);
        t->state = SED_TIMER_PAUSED;
        break;
    case JOB_RESET:
        t->state = SED_TIMER_READY;
        t->length_s = t->default_s;
        sed_alert_remove(s, SED_MAX_ALARMS + s->nav.timer, out);
        break;
    default: s->nav.timer = (uint8_t)((s->nav.timer + 1) % SED_TIMERS); return;
    }
    sed_save(out, SED_REC_TIMERS);
}

int64_t sed_stopwatch_time(const sed_stopwatch *w, int64_t steady)
{
    return w->collected + (w->state == SED_SW_RUNNING ? steady - w->started : 0);
}

void sed_stopwatch_job(sed_state *s, sed_job job, int64_t steady)
{
    sed_stopwatch *w = &s->stopwatch;
    switch (job) {
    case JOB_START:
        w->started = steady;
        w->state = SED_SW_RUNNING;
        w->lap_page = 0;
        break;
    case JOB_STOP:
        w->collected = sed_stopwatch_time(w, steady);
        w->state = SED_SW_STOPPED;
        w->laps_full = false;
        break;
    case JOB_LAP:
        if (w->lap_count < SED_MAX_LAPS) w->lap[w->lap_count++] = sed_stopwatch_time(w, steady);
        else w->laps_full = true;
        break;
    case JOB_OLDER:
        w->lap_page = (w->lap_page + 1) * SED_ROWS_LAPS < w->lap_count ? w->lap_page + 1 : 0;
        break;
    default: *w = (sed_stopwatch){0}; break;
    }
}
