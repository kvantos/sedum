#include "sedum/calendar.h"

int64_t sed_floor_div(int64_t a, int64_t b)
{
    int64_t q = a / b;
    return (a % b != 0 && (a < 0) != (b < 0)) ? q - 1 : q;
}

// Counting years from March puts the leap day at the end, so months follow one formula.
int32_t sed_days_from_date(int32_t year, int month, int day)
{
    year -= month <= 2;
    int32_t era = (int32_t)sed_floor_div(year, 400);
    int32_t yoe = year - era * 400;
    int32_t doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    int32_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

int sed_days_in_month(int32_t year, int month)
{
    static const uint8_t days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    return month == 2 && leap ? 29 : days[month - 1];
}

int sed_weekday(int32_t days)
{
    int32_t w = (days + 3) % 7; // 1970-01-01 was a Thursday
    return w < 0 ? w + 7 : w;
}

bool sed_date_valid(int32_t year, int month, int day)
{
    return year >= SED_YEAR_MIN && year <= SED_YEAR_MAX && month >= 1 && month <= 12 && day >= 1 &&
           day <= sed_days_in_month(year, month);
}

sed_civil sed_civil_from_seconds(int64_t seconds)
{
    int32_t days = (int32_t)sed_floor_div(seconds, 86400);
    int32_t rest = (int32_t)(seconds - (int64_t)days * 86400);
    int32_t z = days + 719468;
    int32_t era = (int32_t)sed_floor_div(z, 146097);
    int32_t doe = z - era * 146097;
    int32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    int32_t mp = (5 * doy + 2) / 153;
    sed_civil c;
    c.day = (uint8_t)(doy - (153 * mp + 2) / 5 + 1);
    c.month = (uint8_t)(mp < 10 ? mp + 3 : mp - 9);
    c.year = yoe + era * 400 + (c.month <= 2);
    c.hour = (uint8_t)(rest / 3600);
    c.minute = (uint8_t)(rest / 60 % 60);
    c.second = (uint8_t)(rest % 60);
    c.weekday = (uint8_t)sed_weekday(days);
    return c;
}

int64_t sed_seconds_from_civil(const sed_civil *c)
{
    return (int64_t)sed_days_from_date(c->year, c->month, c->day) * 86400 + c->hour * 3600 + c->minute * 60 + c->second;
}

#define MOON_MONTH_MS 2551442877 // mean time from new moon to new moon

static int64_t moon_age(int64_t utc)
{
    const int64_t new_moon = 947168374; // a mean new moon, 2000-01-06
    int64_t ms = (utc - new_moon) * 1000;
    return ms - sed_floor_div(ms, MOON_MONTH_MS) * MOON_MONTH_MS;
}

int sed_moon_angle(int64_t utc) { return (int)(moon_age(utc) * 360 / MOON_MONTH_MS); }
int sed_moon_day(int64_t utc) { return (int)(moon_age(utc) / 86400000) + 1; }
