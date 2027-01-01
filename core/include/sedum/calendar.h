// Calendar arithmetic. Days count from 1970-01-01; weekdays count from Monday = 0.
#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int32_t year;
    uint8_t month, day; // from 1
    uint8_t hour, minute, second;
    uint8_t weekday; // 0 = Monday
} sed_civil;

#define SED_YEAR_MIN 2024
#define SED_YEAR_MAX 2099

int32_t sed_days_from_date(int32_t year, int month, int day);
int sed_days_in_month(int32_t year, int month);
int sed_weekday(int32_t days);
bool sed_date_valid(int32_t year, int month, int day);
sed_civil sed_civil_from_seconds(int64_t seconds);
int64_t sed_seconds_from_civil(const sed_civil *c);
// Age of the moon as an angle: 0 = new, 90 = first quarter, 180 = full. Right to about half a day.
int sed_moon_angle(int64_t utc);
// 1 on the first day after new moon, up to 30.
int sed_moon_day(int64_t utc);

int64_t sed_floor_div(int64_t a, int64_t b);
