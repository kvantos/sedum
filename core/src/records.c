// Stored records: version, size, content, checksum. Every value is checked when read.
#include <string.h>

#include "internal.h"

#define VERSION    1
#define NAME_BYTES 32

typedef struct {
    uint8_t *buf;
    const uint8_t *in;
    size_t at, size;
    bool bad;
} cursor;

static void put(cursor *c, uint64_t v, int bytes)
{
    for (int i = 0; i < bytes; i++) c->buf[c->at++] = (uint8_t)(v >> (8 * i));
}

static uint64_t get(cursor *c, int bytes)
{
    uint64_t v = 0;
    if (c->at + (size_t)bytes > c->size) {
        c->bad = true;
        return 0;
    }
    for (int i = 0; i < bytes; i++) v |= (uint64_t)c->in[c->at++] << (8 * i);
    return v;
}

static uint32_t get_max(cursor *c, int bytes, uint32_t min, uint32_t max)
{
    uint32_t v = (uint32_t)get(c, bytes);
    if (v < min || v > max) c->bad = true;
    return v;
}

static uint32_t checksum(const uint8_t *p, size_t n) // CRC-32
{
    uint32_t crc = ~0u;
    while (n--) {
        crc ^= *p++;
        for (int i = 0; i < 8; i++) crc = crc >> 1 ^ (0xEDB88320u & -(crc & 1));
    }
    return ~crc;
}

static void put_zone(cursor *c, uint16_t zone)
{
    char name[NAME_BYTES] = {0};
    strncpy(name, sed_zones[zone].name, NAME_BYTES - 1);
    memcpy(c->buf + c->at, name, NAME_BYTES);
    c->at += NAME_BYTES;
}

static uint16_t get_zone(cursor *c)
{
    char name[NAME_BYTES];
    uint16_t zone = 0;
    if (c->at + NAME_BYTES > c->size) {
        c->bad = true;
        return 0;
    }
    memcpy(name, c->in + c->at, NAME_BYTES);
    name[NAME_BYTES - 1] = 0;
    c->at += NAME_BYTES;
    if (!sed_zone_find(name, &zone)) c->bad = true;
    return zone;
}

size_t sed_record_write(const sed_state *s, sed_record id, uint8_t buf[SED_RECORD_MAX])
{
    cursor c = {.buf = buf};
    put(&c, VERSION, 1);
    put(&c, id, 1);
    switch (id) {
    case SED_REC_CLOCK:
        put_zone(&c, s->clock.home_zone);
        put_zone(&c, s->clock.second_zone);
        put(&c, s->clock.home_dst, 1);
        put(&c, s->clock.second_dst, 1);
        put(&c, s->clock.hour12, 1);
        put(&c, s->clock.fahrenheit, 1);
        put(&c, s->clock.week_from_sunday, 1);
        put(&c, s->clock.date_format, 1);
        put(&c, s->clock.language, 1);
        put(&c, s->clock.face, 1);
        break;
    case SED_REC_DEVICE:
        put(&c, s->device.volume, 1);
        put(&c, s->device.update_interval, 1);
        put(&c, s->device.snooze_minutes, 1);
        put(&c, s->device.turned, 1);
        break;
    case SED_REC_ALARMS:
        put(&c, s->alarm_count, 1);
        for (int i = 0; i < s->alarm_count; i++) {
            const sed_alarm *a = &s->alarm[i];
            put(&c, a->enabled, 1);
            put(&c, a->hour, 1);
            put(&c, a->minute, 1);
            put(&c, a->repeat, 1);
            put(&c, a->weekdays, 1);
            put(&c, a->month_day, 1);
            put(&c, a->year, 2);
            put(&c, a->month, 1);
            put(&c, a->day, 1);
        }
        break;
    default:
        put(&c, (uint64_t)s->correction, 8); // gives the end moments their meaning
        for (int i = 0; i < SED_TIMERS; i++) {
            const sed_timer *t = &s->timer[i];
            put(&c, t->default_s, 4);
            put(&c, t->length_s, 4);
            put(&c, t->state, 1);
            put(&c, (uint64_t)(t->state == SED_TIMER_RUNNING ? t->end : t->remaining), 8);
        }
    }
    put(&c, checksum(buf, c.at), 4);
    return c.at;
}

bool sed_record_read(sed_state *s, sed_record id, const uint8_t *buf, size_t size)
{
    if (size < 6 || size > SED_RECORD_MAX) return false;
    cursor end = {.in = buf, .at = size - 4, .size = size};
    if ((uint32_t)get(&end, 4) != checksum(buf, size - 4)) return false;
    cursor c = {.in = buf, .size = size - 4};
    if (get(&c, 1) != VERSION || get(&c, 1) != (uint64_t)id) return false;
    sed_state n = *s; // changed only when everything is right
    switch (id) {
    case SED_REC_CLOCK:
        n.clock.home_zone = get_zone(&c);
        n.clock.second_zone = get_zone(&c);
        n.clock.home_dst = (uint8_t)get_max(&c, 1, 0, SED_DST_OFF);
        n.clock.second_dst = (uint8_t)get_max(&c, 1, 0, SED_DST_OFF);
        n.clock.hour12 = get_max(&c, 1, 0, 1);
        n.clock.fahrenheit = get_max(&c, 1, 0, 1);
        n.clock.week_from_sunday = get_max(&c, 1, 0, 1);
        n.clock.date_format = (uint8_t)get_max(&c, 1, 0, SED_DATE_FORMATS - 1);
        n.clock.language = (uint8_t)get_max(&c, 1, 0, SED_LANGS - 1);
        if (c.at < c.size) n.clock.face = (uint8_t)get_max(&c, 1, 0, SED_FACES - 1); // absent in the first simulator
        break;
    case SED_REC_DEVICE:
        n.device.volume = (uint8_t)get_max(&c, 1, 0, 10);
        n.device.update_interval = (uint8_t)get_max(&c, 1, 0, SED_UPDATES - 1);
        n.device.snooze_minutes = (uint8_t)get_max(&c, 1, 1, 30);
        if (c.at < c.size) n.device.turned = (uint8_t)get_max(&c, 1, 0, 3); // absent in the first simulator
        break;
    case SED_REC_ALARMS:
        n.alarm_count = (uint8_t)get_max(&c, 1, 0, SED_MAX_ALARMS);
        for (int i = 0; i < n.alarm_count && !c.bad; i++) {
            sed_alarm *a = &n.alarm[i];
            a->enabled = get_max(&c, 1, 0, 1);
            a->hour = (uint8_t)get_max(&c, 1, 0, 23);
            a->minute = (uint8_t)get_max(&c, 1, 0, 59);
            a->repeat = (uint8_t)get_max(&c, 1, 0, SED_REPEATS - 1);
            a->weekdays = (uint8_t)get_max(&c, 1, 0, 127);
            a->month_day = (uint8_t)get_max(&c, 1, 1, 31);
            a->year = (uint16_t)get(&c, 2);
            a->month = (uint8_t)get(&c, 1);
            a->day = (uint8_t)get(&c, 1);
            if (a->repeat == SED_WEEKDAYS && !a->weekdays) c.bad = true;
            if (a->repeat == SED_ON_DATE && !sed_date_valid(a->year, a->month, a->day)) c.bad = true;
        }
        break;
    default:
        n.correction = (int64_t)get(&c, 8);
        for (int i = 0; i < SED_TIMERS; i++) {
            sed_timer *t = &n.timer[i];
            t->default_s = get_max(&c, 4, 1, SED_MAX_TIMER_S);
            t->length_s = get_max(&c, 4, 1, SED_MAX_TIMER_S);
            t->state = (uint8_t)get_max(&c, 1, 0, SED_TIMER_PAUSED);
            int64_t when = (int64_t)get(&c, 8);
            t->end = t->state == SED_TIMER_RUNNING ? when : 0;
            t->remaining = t->state == SED_TIMER_PAUSED ? when : 0;
        }
    }
    if (c.bad || c.at != c.size) return false;
    *s = n;
    return true;
}
