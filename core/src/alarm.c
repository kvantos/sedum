#include "internal.h"

static bool rings_on(const sed_alarm *a, int32_t days)
{
    sed_civil c = sed_civil_from_seconds((int64_t)days * 86400);
    switch (a->repeat) {
    case SED_ONCE:
    case SED_DAILY: return true;
    case SED_WEEKDAYS: return a->weekdays >> c.weekday & 1;
    case SED_ON_DATE: return c.year == a->year && c.month == a->month && c.day == a->day;
    case SED_MONTHLY: {
        int last = sed_days_in_month(c.year, c.month);
        return c.day == (a->month_day < last ? a->month_day : last);
    }
    default: return false;
    }
}

int64_t sed_alarm_next(const sed_state *s, const sed_alarm *a, int64_t after_utc)
{
    int32_t day = (int32_t)sed_floor_div(sed_home_local(s, after_utc), 86400) - 1;
    int32_t last = day + 64; // the longest gap is between two monthly alarms
    if (a->repeat == SED_ON_DATE) day = last = sed_days_from_date(a->year, a->month, a->day);
    for (; day <= last; day++) {
        if (!rings_on(a, day)) continue;
        int64_t local = (int64_t)day * 86400 + a->hour * 3600 + a->minute * 60;
        int64_t utc = sed_local_to_utc(s->clock.home_zone, s->clock.home_dst, local);
        if (utc > after_utc) return utc;
    }
    return ALARM_NEVER;
}

int64_t sed_alarms_next(const sed_state *s, int *which)
{
    int64_t best = ALARM_NEVER;
    if (!s->clock_known) return best;
    for (int i = 0; i < s->alarm_count; i++) {
        if (!s->alarm[i].enabled) continue;
        int64_t t = sed_alarm_next(s, &s->alarm[i], s->alarms_checked);
        if (t < best) {
            best = t;
            if (which) *which = i;
        }
    }
    return best;
}

uint32_t sed_alarm_days(const sed_state *s, int year, int month)
{
    uint32_t days = 0;
    int32_t first = sed_days_from_date(year, month, 1), count = sed_days_in_month(year, month);
    int64_t start = sed_local_to_utc(s->clock.home_zone, s->clock.home_dst, (int64_t)first * 86400) - 1;
    for (int i = 0; i < s->alarm_count; i++) {
        const sed_alarm *a = &s->alarm[i];
        if (!a->enabled) continue;
        bool once = a->repeat == SED_ONCE; // only the next time from now, not from the start of that month
        int64_t t = once || start < s->alarms_checked ? s->alarms_checked : start;
        while ((t = sed_alarm_next(s, a, t)) != ALARM_NEVER) {
            int32_t day = (int32_t)sed_floor_div(sed_home_local(s, t), 86400) - first;
            if (day >= count) break;
            if (day >= 0) days |= 1u << day;
            if (once) break;
        }
    }
    return days;
}

void sed_alarms_check(sed_state *s, sed_effects *out)
{
    if (!s->clock_known) return;
    int64_t now = sed_utc(s->now);
    if (now <= s->alarms_checked) return;
    for (int i = 0; i < s->alarm_count; i++) {
        sed_alarm *a = &s->alarm[i];
        if (!a->enabled) continue;
        int64_t t = sed_alarm_next(s, a, s->alarms_checked);
        if (t > now) continue;
        s->alert[i].hour = a->hour;
        s->alert[i].minute = a->minute;
        sed_alert_raise(s, i, sed_steady(s, t * 1000));
        if (a->repeat == SED_ONCE || a->repeat == SED_ON_DATE) {
            a->enabled = false;
            sed_save(out, SED_REC_ALARMS);
        }
    }
    s->alarms_checked = now;
}
