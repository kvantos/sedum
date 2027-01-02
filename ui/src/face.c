// Draws a face of Main, element by element in the order of its file.
#include "face.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "draw.h"
#include "pixels.h"

static const face_list *faces = &faces_built;

void faces_use(const face_list *list) { faces = list ? list : &faces_built; }

// ---- words of the files ----

// tools/gen_faces.py reads the names from here.
#define VALUE(name, member) {name, offsetof(sed_view, member)}
static const struct {
    const char *name;
    size_t at;
} values[] = {VALUE("time", time),
              VALUE("am pm", am_pm),
              VALUE("dst", dst),
              VALUE("date", date),
              VALUE("weekday", dial_weekday),
              VALUE("day", dial_day),
              VALUE("month and day", dial_date),
              VALUE("home", home),
              VALUE("second place", second_name),
              VALUE("second time", second_time),
              VALUE("second date", second_date),
              VALUE("second month and day", dial_second_date),
              VALUE("temperature", temperature),
              VALUE("humidity", humidity),
              VALUE("climate", dial_climate),
              VALUE("alarm", alarm),
              VALUE("alarm day", alarm_day),
              VALUE("alarm time", alarm_time),
              VALUE("moon day", moon_day_text),
              VALUE("as of", as_of),
              VALUE("message", message)};

static const lv_font_t *const fonts[] = {
    [FACE_SMALL] = &sedum_text_12,       [FACE_NORMAL] = &sedum_text_14,      [FACE_BOLD] = &sedum_bold_16,
    [FACE_LARGE] = &sedum_bold_24,       [FACE_DIGITS_32] = &sedum_digits_32, [FACE_DIGITS_40] = &sedum_digits_40,
    [FACE_DIGITS_56] = &sedum_digits_56,
};

static const char *const symbols[] = {
    [FACE_BELL] = SYMBOL_ALARM,          [FACE_CROSSED_BELL] = SYMBOL_NO_ALARM, [FACE_TIMER] = SYMBOL_TIMER,
    [FACE_STOPWATCH] = SYMBOL_STOPWATCH, [FACE_MUTED] = SYMBOL_MUTED,           [FACE_MISSED] = SYMBOL_MISSED,
    [FACE_WIFI] = SYMBOL_WIFI,           [FACE_BLUETOOTH] = SYMBOL_BLUETOOTH,
};

static uint8_t conditions(const sed_view *v)
{
    return (uint8_t)((v->clock_unset ? 0 : FACE_CLOCK) | (v->info ? FACE_INFO : 0) |
                     (v->alarm_time[0] ? FACE_ALARM : 0) | (v->snoozed ? FACE_SNOOZED : 0) |
                     (v->dst[0] ? FACE_DST : 0));
}

// Puts values in place of their names. An empty value takes the space before it along.
static void fill_in(const sed_view *v, const char *text, char *buf, size_t size)
{
    size_t n = 0;
    while (*text && n + 1 < size) {
        const char *end = *text == '{' ? strchr(text, '}') : NULL;
        if (!end) {
            buf[n++] = *text++;
            continue;
        }
        const char *value = "";
        size_t length = (size_t)(end - text - 1);
        for (size_t i = 0; i < sizeof values / sizeof values[0]; i++)
            if (strlen(values[i].name) == length && !memcmp(values[i].name, text + 1, length))
                value = (const char *)v + values[i].at;
        if (!value[0] && n && buf[n - 1] == ' ') n--;
        for (; *value && n + 1 < size; value++) buf[n++] = *value;
        text = end + 1;
    }
    buf[n] = 0;
}

// ---- texts ----

static int next_y; // below the last text

static const lv_font_t *font_for(const face_element *e, const char *text)
{
    int i = 0;
    while (i + 1 < e->fonts && width_of(fonts[e->font[i]], text) > e->width) i++;
    return fonts[e->font[i]];
}

static bool inverted(const face_element *e, uint8_t now) { return e->invert && (now & e->invert) == e->invert; }

// Breaks the text at spaces. Returns how many lines it became.
static int draw_wrapped(const face_element *e, int y, const lv_font_t *font, char *text)
{
    int lines = 0;
    while (*text) {
        char *end = text + strlen(text), kept = 0;
        while (width_of(font, text) > e->width) {
            char *space = strrchr(text, ' ');
            if (kept) *end = kept;
            if (!space) break;
            end = space;
            kept = ' ';
            *end = 0;
        }
        paint(e->x, y + lines++ * font->line_height, (side)e->align, font, text, false);
        text = end + (kept != 0);
    }
    return lines;
}

static void draw_text(const sed_view *v, const face_element *e, uint8_t now)
{
    char text[160];
    fill_in(v, e->text, text, sizeof text);
    if (!text[0]) return;
    int y = e->y == FACE_NEXT ? next_y : e->y, lines = 1;
    const lv_font_t *font = font_for(e, text);
    if (e->wrap) lines = draw_wrapped(e, y, font, text);
    else paint(e->x, y, (side)e->align, font, text, inverted(e, now));
    next_y = y + e->step + (lines - 1) * font->line_height;
}

// Two texts at the two ends of a row, or of two rows if they are too long.
static void draw_row(const sed_view *v, const face_element *e)
{
    char left[80], right[80], both[164];
    fill_in(v, e->text, left, sizeof left);
    fill_in(v, e->right, right, sizeof right);
    snprintf(both, sizeof both, "%s  %s", left, right);
    int y = e->y == FACE_NEXT ? next_y : e->y;
    const lv_font_t *font = font_for(e, both);
    paint(e->x, y, LEFT, font, left, false);
    if (width_of(font, both) > e->width) y += font->line_height;
    paint(e->x + e->width, y, RIGHT, font, right, false);
    next_y = y + e->step;
}

static void draw_symbol(int x, int y, side align, int which)
{
    paint(x, y, align, &sedum_symbols, symbols[which], false);
}

static void draw_marks(const sed_view *v, const face_element *e)
{
    const bool on[] = {v->mark_timer, v->mark_stopwatch, v->mark_muted, v->mark_missed};
    for (int i = 0, n = 0; i < 4; i++) {
        if (!on[i]) continue;
        int from_edge = n % e->per_row * 15, y = e->y - n / e->per_row * 13;
        draw_symbol(e->align == FACE_RIGHT ? e->x - from_edge : e->x + from_edge, y, (side)e->align, FACE_TIMER + i);
        n++;
    }
}

// As wide as the widest text in it, unless it has a width.
static void draw_box(const sed_view *v, const face_element *e)
{
    char text[3][80];
    int width = e->width;
    for (int i = 0; i < e->texts; i++) {
        fill_in(v, e[1 + i].text, text[i], sizeof text[0]);
        int w = width_of(fonts[e[1 + i].font[0]], text[i]) + 9;
        if (!e->width && w > width) width = w;
    }
    int x = e->align == FACE_RIGHT ? e->x - width + 1 : e->align == FACE_CENTER ? e->x - width / 2 : e->x;
    for (int i = 0; i < e->texts; i++)
        paint(x + (width + 1) / 2, e->y + e[1 + i].y, CENTER, fonts[e[1 + i].font[0]], text[i], false);
    px_box(x, e->y, x + width - 1, e->y + e->height - 1, e->round);
}

// ---- dials ----

static int hour_angle(int minutes, int hours) { return hours == 24 ? minutes : minutes % 720 * 2; }

static void draw_ticks(const face_element *e)
{
    for (int i = 0; i < e->count; i++) {
        if (e->except && i % e->except == 0) continue;
        px_ray(e->x, e->y, &(px_ray_shape){i * TURN / e->count, e->from, e->to, e->thick2, e->thick2, true, !e->white});
    }
}

static void draw_numbers(const face_element *e)
{
    const lv_font_t *font = fonts[e->font[0]];
    for (int i = 1; i <= e->count; i++) {
        char text[12];
        int angle = i * TURN / e->count;
        snprintf(text, sizeof text, "%d", i * e->step);
        int x = e->x + (px_along_x(angle, e->radius) + 8) / 16, y = e->y + (px_along_y(angle, e->radius) + 8) / 16;
        paint(x, y - font->line_height / 2, CENTER, font, text, false);
    }
}

static void draw_hand(const sed_view *v, const face_element *e)
{
    int minutes = e->shows == FACE_HOUR || e->shows == FACE_MINUTE ? v->minutes : v->second_minutes;
    bool hour = e->shows == FACE_HOUR || e->shows == FACE_SECOND_HOUR;
    int angle = hour ? hour_angle(minutes, e->hours) : minutes % 60 * (TURN / 60);
    int beyond = (e->edge2 + 1) / 2; // edge2 is for both sides together
    if (e->edge2)                    // keeps the hand apart from whatever is below it
        px_ray(e->x, e->y,
               &(px_ray_shape){angle, e->from - beyond, e->to + beyond, e->thick2 + e->edge2, e->tip2 + e->edge2, false,
                               e->white});
    px_ray(e->x, e->y, &(px_ray_shape){angle, e->from, e->to, e->thick2, e->tip2, false, !e->white});
}

// The second timezone. Dark while it is night there, from 18:00 to 6:00.
static void draw_zone_dial(const sed_view *v, const face_element *e)
{
    bool night = v->second_minutes < 360 || v->second_minutes >= 1080;
    int r = e->radius;
    px_disc(e->x, e->y, r, true);
    if (!night) px_disc(e->x, e->y, r - 1, false);
    for (int i = 0; i < 12; i++)
        px_ray(e->x, e->y, &(px_ray_shape){i * TURN / 12, i % 3 ? r - 3 : r - 5, r - 3, 2, 2, true, !night});
    px_ray(e->x, e->y, &(px_ray_shape){hour_angle(v->second_minutes, e->hours), -3, r - 7, 6, 4, false, !night});
}

// ---- moon ----

static void draw_moon(const sed_view *v, const face_element *e)
{
    if (v->moon < 0) return;
    const int inner = e->radius - 1;
    px_disc(e->x, e->y, e->radius, true);
    int32_t edge = px_sine(v->moon * 4 + TURN / 4); // cosine: 1 at new moon, -1 at full moon
    bool growing = v->moon < 180;
    for (int y = -inner; y <= inner; y++) {
        int w = 0;
        while ((w + 1) * (w + 1) + y * y <= inner * inner + inner) w++;
        for (int x = -w; x <= w; x++) {
            int from_dark = growing != v->moon_south ? x : -x; // the light grows from the right in the north
            bool light = edge < 0 ? from_dark * 32768 >= w * edge : from_dark * 32768 > w * edge;
            if (light) px_dot(e->x + x, e->y + y, false);
        }
    }
}

// Large dots for the days up to today, small ones for the rest, clockwise from the top.
static void draw_moon_days(const sed_view *v, const face_element *e)
{
    if (v->moon < 0) return;
    for (int i = 0; i < 30; i++) {
        int angle = i * TURN / 30;
        // Rounded from half a dot lower, as a large dot is two dots wide.
        int x = (e->x * 16 + px_along_x(angle, e->radius) + 8) / 16;
        int y = (e->y * 16 + px_along_y(angle, e->radius) + 8) / 16;
        px_dot(x, y, true);
        if (i < v->moon_day) px_dot(x - 1, y, true), px_dot(x, y - 1, true), px_dot(x - 1, y - 1, true);
    }
}

// ---- all together ----

static void draw_element(const sed_view *v, const face_element *e, uint8_t now)
{
    switch ((face_kind)e->kind) {
    case FACE_TEXT: draw_text(v, e, now); break;
    case FACE_ROW: draw_row(v, e); break;
    case FACE_SYMBOL: draw_symbol(e->x, e->y, (side)e->align, e->symbol); break;
    case FACE_MARKS: draw_marks(v, e); break;
    case FACE_LINE: px_line(e->x, e->y, e->x2, e->y2, e->thick2 / 2, !e->white); break;
    case FACE_BOX: draw_box(v, e); break;
    case FACE_DISC: px_disc(e->x, e->y, e->radius, !e->white); break;
    case FACE_TICKS: draw_ticks(e); break;
    case FACE_NUMBERS: draw_numbers(e); break;
    case FACE_HAND: draw_hand(v, e); break;
    case FACE_ZONE_DIAL: draw_zone_dial(v, e); break;
    case FACE_MOON: draw_moon(v, e); break;
    case FACE_MOON_DAYS: draw_moon_days(v, e); break;
    }
}

void draw_face(const sed_view *v)
{
    const face *f = &faces->face[0]; // the lowest number, 0, is always there
    for (int i = 1; i < faces->count; i++)
        if (faces->face[i].number == v->face) f = &faces->face[i];
    uint8_t now = conditions(v);
    next_y = 0;
    for (int i = 0; i < f->elements; i += 1 + f->element[i].texts) {
        const face_element *e = &f->element[i];
        check_source(e->source);
        if ((now & e->when) == e->when && !(now & e->when_not)) draw_element(v, e, now);
    }
    check_source(NULL);
}
