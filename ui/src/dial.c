#include "dial.h"

#include <stdio.h>
#include <string.h>

// Whole numbers only, so that the PC and the device draw the same picture.
// Places are in 1/16 pixel, angles in quarters of a degree from the top, clockwise.
#define FINE 16
#define TURN 1440

#define CX     100
#define CY     99
#define RADIUS 80

#define SMALL_X      62 // dial of the second zone
#define SMALL_RADIUS 17
#define BOX_RIGHT    150 // window with weekday and day
#define BOX_TOP      (CY - 15)
#define BOX_END      (CY + 15)

static uint8_t *pixels;

static void dot(int x, int y, bool black)
{
    if (x < 0 || y < 0 || x >= SED_WIDTH || y >= SED_HEIGHT) return;
    uint8_t bit = (uint8_t)(0x80 >> (x % 8));
    uint8_t *p = &pixels[y * (SED_WIDTH / 8) + x / 8];
    *p = (uint8_t)(black ? *p & ~bit : *p | bit);
}

static int32_t sine(int quarter_degrees)
{
    int a = (quarter_degrees % TURN + TURN) % TURN;
    int32_t low = lv_trigo_sin((int16_t)(a / 4)), high = lv_trigo_sin((int16_t)(a / 4 + 1));
    return low + (high - low) * (a % 4) / 4;
}

static int along_x(int angle, int r) { return (int)(sine(angle) * r * FINE / 32768); }
static int along_y(int angle, int r) { return (int)(-sine(angle + TURN / 4) * r * FINE / 32768); }

// Every pixel within half a width of the line. All values in 1/16 pixel.
static void line(int x0, int y0, int x1, int y1, int half, bool black)
{
    int64_t dx = x1 - x0, dy = y1 - y0, length2 = dx * dx + dy * dy;
    int left = (LV_MIN(x0, x1) - half) / FINE - 1, right = (LV_MAX(x0, x1) + half) / FINE + 1;
    int top = (LV_MIN(y0, y1) - half) / FINE - 1, bottom = (LV_MAX(y0, y1) + half) / FINE + 1;
    for (int y = top; y <= bottom; y++) {
        for (int x = left; x <= right; x++) {
            int64_t px = x * FINE - x0, py = y * FINE - y0;
            int64_t t = px * dx + py * dy; // how far along the line
            int64_t d2;                    // squared distance from it
            if (length2 == 0 || t <= 0) {
                d2 = px * px + py * py;
            } else if (t >= length2) {
                d2 = (px - dx) * (px - dx) + (py - dy) * (py - dy);
            } else {
                int64_t cross = px * dy - py * dx;
                d2 = cross * cross / length2;
            }
            if (d2 <= (int64_t)half * half) dot(x, y, black);
        }
    }
}

static void ray(int cx, int cy, int angle, int from, int to, int half, bool black)
{
    line(cx * FINE + along_x(angle, from), cy * FINE + along_y(angle, from), cx * FINE + along_x(angle, to),
         cy * FINE + along_y(angle, to), half, black);
}

static void disc(int cx, int cy, int r, bool black)
{
    line(cx * FINE, cy * FINE, cx * FINE, cy * FINE, r * FINE, black);
}

// A white edge keeps a hand apart from whatever is below it.
static void hand(int angle, int length, int half)
{
    ray(CX, CY, angle, -12, length, half + 24, false);
    ray(CX, CY, angle, -12, length, half, true);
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
        int x = CX + (along_x(angle, r) + FINE / 2) / FINE, y = CY + (along_y(angle, r) + FINE / 2) / FINE;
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
        for (int m = 0; m < 60; m++) ray(CX, CY, m * 24, m % 5 ? 77 : day ? 75 : 72, RADIUS, m % 5 ? 8 : 20, true);
        for (int h = 0; day && !v->info && h < 24; h++)
            if (h % 2) ray(CX, CY, h * 60, 60, 64, 8, true);
        return;
    }
    // 5 minutes on the 12-hour face, 15 minutes on the 24-hour face
    int steps = day ? 96 : 144, hour = day ? 4 : 12;
    for (int i = 0; i < steps; i++) {
        bool full = i % hour == 0, half = i % (hour / 2) == 0;
        ray(CX, CY, i * TURN / steps, full ? 70 : half ? 73 : 77, RADIUS, full ? 16 : 8, true);
    }
}

// Hour hand only. The dial is dark while it is night there, from 18:00 to 6:00.
static void small_dial(const sed_view *v)
{
    bool night = v->second_minutes < 360 || v->second_minutes >= 1080;
    disc(SMALL_X, CY, SMALL_RADIUS, true);
    if (!night) disc(SMALL_X, CY, SMALL_RADIUS - 1, false);
    for (int i = 0; i < 12; i++) ray(SMALL_X, CY, i * TURN / 12, i % 3 ? 14 : 12, 14, 8, !night);
    ray(SMALL_X, CY, hour_angle(v, v->second_minutes), -3, 10, 20, !night);
}

static void box(int x, int y, int right, int bottom)
{
    for (int i = x + 3; i <= right - 3; i++) dot(i, y, true), dot(i, bottom, true);
    for (int i = y + 3; i <= bottom - 3; i++) dot(x, i, true), dot(right, i, true);
    for (int k = 1; k <= 2; k++) { // round corners
        dot(x + k, y + 3 - k, true), dot(right - k, y + 3 - k, true);
        dot(x + k, bottom - 3 + k, true), dot(right - k, bottom - 3 + k, true);
    }
}

void dial_shapes(const sed_view *v, uint8_t *picture)
{
    pixels = picture;
    ticks(v);
    small_dial(v);
    int x, width;
    box_size(v, &x, &width);
    box(x, BOX_TOP, x + width, BOX_END);
    if (v->info) return;

    int hour = hour_angle(v, v->minutes);
    if (one_hand(v)) {
        hand(hour, 74, 20);
    } else {
        hand(hour, 44, 52);
        hand(v->minutes % 60 * 24, 72, 28);
    }
    disc(CX, CY, 5, true);
    disc(CX, CY, 1, false);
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
        int x = (MOON_X * FINE + along_x(angle, 16) + FINE / 2) / FINE;
        int y = (MOON_Y * FINE + along_y(angle, 16) + FINE / 2) / FINE;
        dot(x, y, true);
        if (i < v->moon_day) dot(x - 1, y, true), dot(x, y - 1, true), dot(x - 1, y - 1, true);
    }
}

void moon_shape(const sed_view *v, uint8_t *picture)
{
    if (v->moon < 0) return;
    pixels = picture;
    moon_days(v);
    if (v->info) return; // the number of the day is here
    const int r = 12, inner = r - 1;
    disc(MOON_X, MOON_Y, r, true);
    int32_t edge = sine(v->moon * 4 + TURN / 4); // cosine: 1 at new moon, -1 at full moon
    bool growing = v->moon < 180;
    for (int y = -inner; y <= inner; y++) {
        int w = 0;
        while ((w + 1) * (w + 1) + y * y <= inner * inner) w++;
        for (int x = -w; x <= w; x++) {
            int from_dark = growing != v->moon_south ? x : -x; // the light grows from the right in the north
            bool light = edge < 0 ? from_dark * 32768 >= w * edge : from_dark * 32768 > w * edge;
            if (light) dot(MOON_X + x, MOON_Y + y, false);
        }
    }
}
