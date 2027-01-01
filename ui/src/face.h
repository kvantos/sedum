// What a face of Main consists of. tools/gen_faces.py writes these tables from ui/faces/*.toml, where README.md
// explains every word. Without LVGL, so that the simulator can compile a changed table by itself.
#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    FACE_TEXT,
    FACE_ROW,
    FACE_SYMBOL,
    FACE_MARKS,
    FACE_LINE,
    FACE_BOX,
    FACE_DISC,
    FACE_TICKS,
    FACE_NUMBERS,
    FACE_HAND,
    FACE_ZONE_DIAL,
    FACE_MOON,
    FACE_MOON_DAYS
} face_kind;

typedef enum { FACE_LEFT, FACE_CENTER, FACE_RIGHT } face_align;
typedef enum {
    FACE_SMALL,
    FACE_NORMAL,
    FACE_BOLD,
    FACE_LARGE,
    FACE_DIGITS_32,
    FACE_DIGITS_40,
    FACE_DIGITS_56
} face_font;
typedef enum {
    FACE_BELL,
    FACE_CROSSED_BELL,
    FACE_TIMER,
    FACE_STOPWATCH,
    FACE_MUTED,
    FACE_MISSED,
    FACE_WIFI,
    FACE_BLUETOOTH
} face_symbol;
typedef enum { FACE_HOUR, FACE_MINUTE, FACE_SECOND_HOUR, FACE_SECOND_MINUTE } face_shows;

// Conditions, as bits
enum { FACE_CLOCK = 1, FACE_INFO = 2, FACE_ALARM = 4, FACE_SNOOZED = 8, FACE_DST = 16 };

#define FACE_NEXT  INT16_MIN // as y: below the last text
#define FACE_FONTS 3

typedef struct {
    const char *source; // file and line, for messages
    uint8_t kind;
    uint8_t when, when_not; // conditions
    uint8_t invert;         // white on black while these hold
    const char *text, *right;
    uint8_t font[FACE_FONTS], fonts; // the first that fits into width
    uint8_t align, symbol, shows, hours, round, per_row;
    uint8_t texts; // box: so many of the following elements belong into it
    bool white, wrap;
    int16_t x, y, x2, y2, width, height;
    int16_t radius, from, to, count, except, step;
    int16_t thick2, tip2, edge2; // in half dots
} face_element;

typedef struct {
    uint8_t number;
    const face_element *element;
    int16_t elements;
} face;

typedef struct {
    const face *face;
    int count;
} face_list;

extern const face_list faces_built; // in the firmware

// For the simulator: draw from other tables, or from the built ones again with NULL.
void faces_use(const face_list *list);
