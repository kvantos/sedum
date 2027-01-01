// What a screen shows, as finished text. The UI only draws it.
#pragma once

#include "sedum/sedum.h"

typedef enum {
    SED_SCREEN_MAIN,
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
    bool has_bar; // every screen except Main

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
    char home[64], second_name[48], second_time[24], dst[24], climate[32], alarm[64], as_of[32];
    bool mark_timer, mark_stopwatch, mark_muted, mark_missed;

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
