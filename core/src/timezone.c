#include "sedum/timezone.h"

#include <string.h>

#include "sedum/calendar.h"

// Local seconds of a yearly rule such as "last Sunday of March, 03:00".
static int64_t rule_moment(int32_t year, const sed_dst_date *d)
{
    int32_t first = sed_days_from_date(year, d->month, 1);
    int first_weekday = (sed_weekday(first) + 1) % 7; // from Sunday, as in the rule
    int day = (d->weekday - first_weekday + 7) % 7 + (d->week - 1) * 7;
    while (day >= sed_days_in_month(year, d->month)) day -= 7;
    return (int64_t)(first + day) * 86400 + d->time;
}

static int32_t auto_offset(const sed_zone *z, int64_t utc)
{
    if (z->extra_count && utc < z->extra[z->extra_count - 1].utc) {
        int i = z->extra_count - 1;
        while (i > 0 && utc < z->extra[i].utc) i--;
        return z->extra[i].offset;
    }
    if (!z->has_dst) return z->standard;
    int32_t year = sed_civil_from_seconds(utc + z->standard).year;
    int64_t start = rule_moment(year, &z->start) - z->standard;
    int64_t end = rule_moment(year, &z->end) - z->summer;
    bool summer = start < end ? (utc >= start && utc < end) : !(utc >= end && utc < start);
    return summer ? z->summer : z->standard;
}

int32_t sed_zone_offset(uint16_t zone, uint8_t dst_mode, int64_t utc, bool *is_dst)
{
    const sed_zone *z = &sed_zones[zone < sed_zone_count ? zone : 0];
    int32_t offset;
    if (dst_mode == SED_DST_ON) offset = z->has_dst ? z->summer : z->standard + 3600;
    else if (dst_mode == SED_DST_OFF) offset = z->standard;
    else offset = auto_offset(z, utc);
    if (is_dst) *is_dst = offset > z->standard;
    return offset;
}

int64_t sed_local_to_utc(uint16_t zone, uint8_t dst_mode, int64_t local)
{
    int32_t before = sed_zone_offset(zone, dst_mode, local - 86400, NULL);
    int32_t after = sed_zone_offset(zone, dst_mode, local + 86400, NULL);
    int64_t first = local - before, second = local - after;
    // The earlier offset gives the earlier moment when a time exists twice.
    if (sed_zone_offset(zone, dst_mode, first, NULL) == before) return first;
    if (sed_zone_offset(zone, dst_mode, second, NULL) == after) return second;
    // Skipped: the change lies between the two guesses.
    int64_t lo = second, hi = first;
    while (hi - lo > 1) {
        int64_t mid = lo + (hi - lo) / 2;
        if (sed_zone_offset(zone, dst_mode, mid, NULL) == before) lo = mid;
        else hi = mid;
    }
    return hi;
}

bool sed_zone_find(const char *name, uint16_t *zone)
{
    for (uint16_t i = 0; i < sed_zone_count; i++) {
        if (strcmp(sed_zones[i].name, name) == 0) {
            *zone = i;
            return true;
        }
    }
    return false;
}
