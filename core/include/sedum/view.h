// What a screen shows, as finished text. The UI only draws it.
#pragma once

#include "sedum/sedum.h"

typedef enum {
    SED_SCREEN_MAIN,
    SED_SCREEN_CALENDAR,
    SED_SCREEN_LIST,
    SED_SCREEN_EDIT,
    SED_SCREEN_BIG,
    SED_SCREEN_CONFIRM,
    SED_SCREEN_ALERT
} sed_screen;

#define SED_ROWS      6
#define SED_ROWS_LAPS 4 // laps shown at once

typedef struct {
    sed_screen screen;
    bool has_bar;   // every screen except Main's faces
    uint8_t turned; // quarter turns of the picture, clockwise

    // In the bar, or on Main
    char time[16];
    char date[32];
    char am_pm[4];
    int8_t battery; // percent, or -1
    bool battery_low, wifi, bluetooth;

    struct {
        char press[32], hold[32];
    } label[SED_BTN_COUNT];

    // Main
    bool clock_unset;
    uint8_t face;           // number of a face that exists
    char home[64], dst[16]; // dst is empty while it is off
    char second_name[48], second_date[24], second_time[32], alarm[80], as_of[32];
    char temperature[16], humidity[8];
    int16_t moon;     // 0 = new, 90 = first quarter, 180 = full, or -1
    bool moon_south;  // seen from the south, where the light comes from the other side
    uint8_t moon_day; // 1 to 30
    char moon_day_text[4];
    bool info;    // without hands: show what they cover, and the day of the moon
    bool snoozed; // the next alarm is a snoozed one
    // The same for faces with hands, in short forms
    int16_t minutes, second_minutes; // since midnight
    char dial_weekday[16], dial_day[4], dial_date[32], dial_second_date[32], dial_climate[16], alarm_day[24],
        alarm_time[16];
    bool mark_timer, mark_stopwatch, mark_muted, mark_missed;

    // Calendar
    char column[7][16];   // weekdays
    uint8_t first_column; // of the 1st
    uint8_t days, today;  // today is 0 in other months
    uint32_t alarm_days;  // bit 0 is the 1st

    // Other screens
    char title[64];
    char big[16];
    char below[64]; // a line under the big text
    struct {
        char left[64], right[48];
        bool dimmed; // an alarm that is off
    } row[SED_ROWS];
    uint8_t rows;
    int8_t selected; // row, or -1
    bool more_above, more_below;
    char value[64];                 // being edited
    uint8_t mark_from, mark_length; // active part of it, in bytes
    char message[160];
} sed_view;

void sed_view_build(const sed_state *s, int64_t chip_ms, sed_view *v);
