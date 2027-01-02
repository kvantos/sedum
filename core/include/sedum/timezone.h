// Timezones from the built-in table (tools/gen_tz.py). Works without a network.
#pragma once

#include "sedum/sedum.h"

typedef struct {
    uint8_t month, week, weekday; // week 5 = last; weekday 0 = Sunday, as in the database
    int32_t time;                 // seconds after local midnight; may be negative or beyond 24 h
} sed_dst_date;

typedef struct {
    int64_t utc;
    int32_t offset;
} sed_extra_date;

typedef struct {
    const char *name; // as in the database, for storage
    const char *place;
    uint8_t region;
    bool south; // of the equator: the moon is seen the other way round
    bool has_dst;
    int32_t standard, summer; // seconds east of UTC
    sed_dst_date start, end;
    const sed_extra_date *extra; // take priority until the last of them
    uint8_t extra_count;
} sed_zone;

extern const sed_zone sed_zones[];
extern const uint16_t sed_zone_count;
extern const char *const sed_regions[];
extern const uint8_t sed_region_count;
extern const uint16_t sed_region_first[]; // first zone of each region, plus the end
extern const char sed_tz_version[];

int32_t sed_zone_offset(uint16_t zone, uint8_t dst_mode, int64_t utc, bool *is_dst);

// A time that does not exist gives the moment the clocks change; one that exists twice gives the first.
int64_t sed_local_to_utc(uint16_t zone, uint8_t dst_mode, int64_t local);

// Position of a zone by its stored name; false if it is not in the table.
bool sed_zone_find(const char *name, uint16_t *zone);
