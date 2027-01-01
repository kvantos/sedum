#include "dial.h"
#include "pixels.h"

#include <stdio.h>
#include <string.h>

#define CX     100
#define CY     99
#define RADIUS 80

#define SMALL_X      62 // dial of the second zone
#define SMALL_RADIUS 17
#define BOX_RIGHT    150 // window with weekday and day
#define BOX_TOP      (CY - 15)
#define BOX_END      (CY + 15)

// A white edge keeps a hand apart from whatever is below it.
static void hand(int angle, int length, int width, int tip)
{
    px_ray(CX, CY, &(px_ray_shape){angle, -14, length + 2, 2 * width + 3, 2 * tip + 3, .black = false});
    px_ray(CX, CY, &(px_ray_shape){angle, -12, length, 2 * width, 2 * tip, .black = true});
}

static void tick(int cx, int cy, int angle, int from, int to, int width, bool black)
{
    px_ray(cx, cy, &(px_ray_shape){angle, from, to, 2 * width, 2 * width, .flat = true, .black = black});
}

static bool one_hand(const sed_view *v) { return v->face == SED_FACE_ONE_12 || v->face == SED_FACE_ONE_24; }
static bool day_dial(const sed_view *v) { return v->face == SED_FACE_24 || v->face == SED_FACE_ONE_24; }

static int hour_angle(const sed_view *v, int minutes) { return day_dial(v) ? minutes % 1440 : minutes % 720 * 2; }

static void box_size(const sed_view *v, int *x, int *width)
{
    int a = width_of(&sedum_text_12, v->dial_weekday), b = width_of(&sedum_bold_16, v->dial_day);
    *width = (a > b ? a : b) + 8;
    *x = BOX_RIGHT - *width;
}

static void numbers(const sed_view *v)
{
    bool day = day_dial(v);
    const lv_font_t *font = day ? &sedum_text_12 : &sedum_bold_16;
    for (int i = 1; i <= 12; i++) {
        char text[12];
        int angle = i * TURN / 12, r = day ? 62 : 61;
        snprintf(text, sizeof text, "%d", day ? 2 * i : i);
        int x = CX + (px_along_x(angle, r) + 8) / 16, y = CY + (px_along_y(angle, r) + 8) / 16;
        put(x, y - font->line_height / 2, CENTER, font, text, false);
    }
}

void dial_texts(const sed_view *v)
{
    int x, width;
    box_size(v, &x, &width);
    put(x + width / 2 + 1, BOX_TOP + 2, CENTER, &sedum_text_12, v->dial_weekday, false);
    put(x + width / 2 + 1, BOX_TOP + 14, CENTER, &sedum_bold_16, v->dial_day, false);
    if (v->info) { // the numbers give way to both places and their times
        char time[48];
        snprintf(time, sizeof time, "%s%s%s%s%s", v->time, v->am_pm[0] ? " " : "", v->am_pm, v->dst[0] ? " " : "",
                 v->dst);
        put(CX, CY - 58, CENTER, &sedum_text_12, v->dial_date, false);
        put(CX, CY - 46, CENTER, &sedum_bold_16, time, false);
        put(CX, CY - 30, CENTER, &sedum_text_12, v->home, false);
        put(CX, CY + 18, CENTER, &sedum_text_12, v->second_name, false);
        put(CX, CY + 30, CENTER, &sedum_bold_16, v->second_time, false);
        put(CX, CY + 47, CENTER, &sedum_text_12, v->dial_second_date, false);
    } else {
        numbers(v);
        put(CX, CY + 20, CENTER, &sedum_symbols, v->alarm_time[0] ? SYMBOL_ALARM : SYMBOL_NO_ALARM, false);
        put(CX, CY + 32, CENTER, &sedum_text_12, v->as_of, false);
    }

    // The corners beside the dial
    put(MARGIN, 18, LEFT, &sedum_text_12, v->alarm_time, v->snoozed);
    put(MARGIN, 30, LEFT, &sedum_text_12, v->alarm_day, v->snoozed);
    put(SED_WIDTH - MARGIN, 169, RIGHT, &sedum_text_12, v->dial_climate, false);
}

static void ticks(const sed_view *v)
{
    bool day = day_dial(v);
    if (!one_hand(v)) { // minutes, and the hours inside them on the 24-hour face
        for (int m = 0; m < 60; m++) tick(CX, CY, m * 24, m % 5 ? 77 : day ? 75 : 72, RADIUS, m % 5 ? 1 : 3, true);
        for (int h = 0; day && !v->info && h < 24; h++)
            if (h % 2) tick(CX, CY, h * 60, 60, 64, 1, true);
        return;
    }
    // 5 minutes on the 12-hour face, 15 minutes on the 24-hour face
    int steps = day ? 96 : 144, hour = day ? 4 : 12;
    for (int i = 0; i < steps; i++) {
        bool full = i % hour == 0, half = i % (hour / 2) == 0;
        tick(CX, CY, i * TURN / steps, full ? 70 : half ? 73 : 77, RADIUS, full ? 3 : 1, true);
    }
}

// Hour hand only. The dial is dark while it is night there, from 18:00 to 6:00.
static void small_dial(const sed_view *v)
{
    bool night = v->second_minutes < 360 || v->second_minutes >= 1080;
    px_disc(SMALL_X, CY, SMALL_RADIUS, true);
    if (!night) px_disc(SMALL_X, CY, SMALL_RADIUS - 1, false);
    for (int i = 0; i < 12; i++) tick(SMALL_X, CY, i * TURN / 12, i % 3 ? 14 : 12, 14, 1, !night);
    px_ray(SMALL_X, CY, &(px_ray_shape){hour_angle(v, v->second_minutes), -3, 10, 6, 4, .black = !night});
}

void dial_shapes(const sed_view *v, uint8_t *picture)
{
    px_begin(picture);
    ticks(v);
    small_dial(v);
    int x, width;
    box_size(v, &x, &width);
    px_box(x, BOX_TOP, x + width, BOX_END, 3);
    if (v->info) return;

    int hour = hour_angle(v, v->minutes);
    if (one_hand(v)) {
        hand(hour, 74, 4, 2);
    } else {
        hand(hour, 46, 8, 4);
        hand(v->minutes % 60 * 24, 73, 5, 2);
    }
    px_disc(CX, CY, 5, true);
    px_disc(CX, CY, 1, false);
}

void moon_text(const sed_view *v)
{
    if (v->moon < 0 || !v->info) return;
    char day[12];
    snprintf(day, sizeof day, "%d", v->moon_day);
    put(MOON_X, MOON_Y - 8, CENTER, &sedum_bold_16, day, false);
}

// Large dots for the days up to today, small ones for the rest, clockwise from the top.
static void moon_days(const sed_view *v)
{
    for (int i = 0; i < 30; i++) {
        int angle = i * TURN / 30;
        // Places are rounded from half a pixel lower, as a large dot is two pixels wide.
        int x = (MOON_X * 16 + px_along_x(angle, 16) + 8) / 16;
        int y = (MOON_Y * 16 + px_along_y(angle, 16) + 8) / 16;
        px_dot(x, y, true);
        if (i < v->moon_day) px_dot(x - 1, y, true), px_dot(x, y - 1, true), px_dot(x - 1, y - 1, true);
    }
}

void moon_shape(const sed_view *v, uint8_t *picture)
{
    if (v->moon < 0) return;
    px_begin(picture);
    moon_days(v);
    if (v->info) return; // the number of the day is here
    const int r = 12, inner = r - 1;
    px_disc(MOON_X, MOON_Y, r, true);
    int32_t edge = px_sine(v->moon * 4 + TURN / 4); // cosine: 1 at new moon, -1 at full moon
    bool growing = v->moon < 180;
    for (int y = -inner; y <= inner; y++) {
        int w = 0;
        while ((w + 1) * (w + 1) + y * y <= inner * inner + inner) w++;
        for (int x = -w; x <= w; x++) {
            int from_dark = growing != v->moon_south ? x : -x; // the light grows from the right in the north
            bool light = edge < 0 ? from_dark * 32768 >= w * edge : from_dark * 32768 > w * edge;
            if (light) px_dot(MOON_X + x, MOON_Y + y, false);
        }
    }
}
