#include "internal.h"

#define RING_MS          (60 * 1000)
#define MAX_AUTO_SNOOZES 3

void sed_alert_raise(sed_state *s, int which, int64_t due_steady)
{
    sed_alert *a = &s->alert[which];
    a->state = SED_ALERT_WAITING;
    a->auto_snoozes = 0;
    a->due = due_steady;
}

static void silence(sed_state *s, sed_effects *out)
{
    s->ringing = -1;
    s->nav.idle_since = sed_steady(s, s->now);
    out->sound = SED_SOUND_STOP;
    sed_need_redraw(out, SED_REDRAW_PARTIAL);
}

void sed_alert_remove(sed_state *s, int which, sed_effects *out)
{
    s->alert[which].state = SED_ALERT_NONE;
    if (s->ringing == which) silence(s, out);
}

void sed_alert_stop(sed_state *s, sed_effects *out)
{
    if (s->ringing >= 0) sed_alert_remove(s, s->ringing, out);
}

void sed_alert_snooze(sed_state *s, bool by_itself, sed_effects *out)
{
    if (s->ringing < 0) return;
    sed_alert *a = &s->alert[s->ringing];
    int64_t from = by_itself ? a->until : sed_steady(s, s->now);
    if (by_itself && a->auto_snoozes >= MAX_AUTO_SNOOZES) {
        a->state = SED_ALERT_MISSED;
    } else {
        a->state = SED_ALERT_SNOOZED;
        a->auto_snoozes = by_itself ? a->auto_snoozes + 1 : 0;
        a->until = from + s->device.snooze_minutes * 60000;
    }
    silence(s, out);
}

void sed_alerts_check(sed_state *s, sed_effects *out)
{
    int64_t now = sed_steady(s, s->now);
    if (s->ringing >= 0 && s->alert[s->ringing].until <= now) sed_alert_snooze(s, true, out);
    for (int i = 0; i < SED_ALERTS; i++)
        if (s->alert[i].state == SED_ALERT_SNOOZED && s->alert[i].until <= now) s->alert[i].state = SED_ALERT_WAITING;
    if (s->ringing >= 0) return;

    int next = -1;
    for (int i = 0; i < SED_ALERTS; i++)
        if (s->alert[i].state == SED_ALERT_WAITING && (next < 0 || s->alert[i].due < s->alert[next].due)) next = i;
    if (next < 0) return;
    s->ringing = (int8_t)next;
    s->alert[next].state = SED_ALERT_RINGING;
    s->alert[next].until = now + RING_MS;
    // A button already held down belongs to the screen before the alert.
    for (int b = 0; b < SED_BTN_COUNT; b++) s->press[b].at = SED_NEVER;
    for (int b = 0; b < SED_BTN_COUNT; b++) s->press[b].phase = 0;
    out->sound = next < SED_MAX_ALARMS ? SED_SOUND_ALARM : SED_SOUND_TIMER;
    out->volume = s->device.volume;
    sed_need_redraw(out, SED_REDRAW_PARTIAL);
}

int64_t sed_alerts_next(const sed_state *s)
{
    int64_t best = SED_NEVER;
    for (int i = 0; i < SED_ALERTS; i++) {
        const sed_alert *a = &s->alert[i];
        bool timed = a->state == SED_ALERT_SNOOZED || a->state == SED_ALERT_RINGING;
        if (timed && a->until < best) best = a->until;
    }
    return best;
}
