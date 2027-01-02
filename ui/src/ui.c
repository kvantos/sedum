#include "sedum/ui.h"

#include <stdio.h>
#include <string.h>

#include "draw.h"
#include "pixels.h"

static sed_layout layout;
static lv_display_t *display;
static uint8_t buffer[8 + SED_PICTURE_BYTES] __attribute__((aligned(4))); // LVGL puts a palette of 8 bytes first

#ifdef SEDUM_UI_CHECK
static struct {
    int x1, y1, x2, y2;
} placed[64];
static int placed_count, faults;
static char fault_text[200];
static const char *source;

void check_source(const char *file_and_line) { source = file_and_line; }

static void fault(const char *what, const char *text)
{
    if (!faults++)
        snprintf(fault_text, sizeof fault_text, "%s%s%s: '%s'", source ? source : "", source ? ": " : "", what, text);
}

static void check_place(int x, int y, int w, int h, const char *text)
{
    if (x < 0 || y < 0 || x + w > SED_WIDTH || y + h > SED_HEIGHT) fault("cut off", text);
    for (int i = 0; i < placed_count; i++)
        if (x < placed[i].x2 && placed[i].x1 < x + w && y < placed[i].y2 && placed[i].y1 < y + h)
            fault("overlaps", text);
    if (placed_count < 64) {
        placed[placed_count].x1 = x, placed[placed_count].y1 = y;
        placed[placed_count].x2 = x + w, placed[placed_count++].y2 = y + h;
    }
}

static void check_characters(const lv_font_t *font, const char *text)
{
    for (uint32_t i = 0; text[i];) {
        uint32_t c = px_next_character(text, &i);
        lv_font_glyph_dsc_t g;
        if (c != '\n' && (!lv_font_get_glyph_dsc(font, &g, c, 0) || g.is_placeholder)) fault("missing character", text);
    }
}

// LVGL leaves out what it has no memory for, without a word. A quarter has to stay free.
static size_t memory_used;

static void check_memory(void)
{
    lv_mem_monitor_t m;
    lv_mem_monitor(&m);
    if (m.max_used > memory_used) memory_used = m.max_used;
    if (m.max_used > m.total_size / 4 * 3) fault("too little memory", "");
}

size_t sed_ui_memory(void) { return memory_used; }
int sed_ui_faults(void) { return faults; }
const char *sed_ui_fault_text(void) { return fault_text; }
#else
#define check_place(x, y, w, h, text) ((void)(h))
#define check_characters(font, text)  ((void)0)
#define check_memory()                ((void)0)
#endif

static void flush(lv_display_t *d, const lv_area_t *area, uint8_t *pixels)
{
    (void)area;
    (void)pixels;
    lv_display_flush_ready(d);
}

static uint32_t no_time(void) { return 0; } // nothing is animated

void sed_ui_init(const sed_layout *l)
{
    layout = *l;
    lv_init();
    lv_tick_set_cb(no_time);
    display = lv_display_create(SED_WIDTH, SED_HEIGHT);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_I1);
    lv_display_set_buffers(display, buffer, NULL, sizeof buffer, LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(display, flush);
    lv_obj_t *screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_scrollable(screen, false);
}

int width_of(const lv_font_t *font, const char *text)
{
    // All our fonts have one width for every character, and LVGL's own function ignores a space at the end.
    int n = 0;
    for (const char *p = text; *p; p++) n += (*p & 0xC0) != 0x80;
    return n * lv_font_get_glyph_width(font, font == &sedum_symbols ? 0xE000 : '0', 0);
}

void put(int x, int y, side align, const lv_font_t *font, const char *text, bool inverted)
{
    if (!text[0]) return;
    int w = width_of(font, text);
    if (align == CENTER) x -= w / 2;
    if (align == RIGHT) x -= w;
    check_place(x, y, w, font->line_height, text);
    check_characters(font, text);
    lv_obj_t *label = lv_label_create(lv_screen_active());
    check_memory();
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_CLIP);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, inverted ? lv_color_white() : lv_color_black(), 0);
    if (inverted) {
        lv_obj_set_style_bg_color(label, lv_color_black(), 0);
        lv_obj_set_style_bg_opa(label, LV_OPA_COVER, 0);
    }
    lv_obj_set_pos(label, x, y);
}

void paint(int x, int y, side align, const lv_font_t *font, const char *text, bool inverted)
{
    if (!text[0]) return;
    int w = width_of(font, text);
    if (align == CENTER) x -= w / 2;
    if (align == RIGHT) x -= w;
    check_place(x, y, w, font->line_height, text);
    check_characters(font, text);
    if (inverted)
        for (int i = 0; i < w * font->line_height; i++) px_dot(x + i % w, y + i / w, true);
    px_text(x, y, font, text, !inverted);
}

int put_wrapped(int y, int max_height, const lv_font_t *font, const char *text)
{
    if (!text[0]) return 0;
    int w = SED_WIDTH - 4 * MARGIN;
    lv_point_t size;
    lv_text_get_size(&size, text, font, 0, 0, w, LV_TEXT_FLAG_NONE);
    check_characters(font, text);
    check_place(2 * MARGIN, y, size.x, size.y > max_height ? SED_HEIGHT : size.y, text);
    lv_obj_t *label = lv_label_create(lv_screen_active());
    lv_obj_set_width(label, w);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(label, lv_color_black(), 0);
    lv_obj_set_pos(label, 2 * MARGIN, y);
    return size.y;
}

void put_box(int x, int y, int w, int h, bool black)
{
    lv_obj_t *box = lv_obj_create(lv_screen_active());
    lv_obj_remove_style_all(box);
    lv_obj_set_style_bg_color(box, black ? lv_color_black() : lv_color_white(), 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_set_size(box, w, h);
    lv_obj_set_pos(box, x, y);
}

const lv_font_t *fitting(const char *text, int width, const lv_font_t *const fonts[], int count)
{
    for (int i = 0; i < count; i++)
        if (width_of(fonts[i], text) <= width) return fonts[i];
    return fonts[count - 1];
}

// ---- shared by all screens ----

static int status_width(const sed_view *v)
{
    char text[8];
    snprintf(text, sizeof text, "%d%%", v->battery);
    return (v->battery >= 0 ? width_of(&sedum_text_14, text) + 3 : 0) + 13 * (v->bluetooth + v->wifi);
}

// x is the right edge. Returns where free space ends.
static int draw_status(const sed_view *v, int x, int y)
{
    char text[8];
    if (v->battery >= 0) {
        snprintf(text, sizeof text, "%d%%", v->battery);
        put(x, y, RIGHT, &sedum_text_14, text, v->battery_low);
        x -= width_of(&sedum_text_14, text) + 3;
    }
    if (v->bluetooth) put(x, y + 1, RIGHT, &sedum_symbols, SYMBOL_BLUETOOTH, false), x -= 13;
    if (v->wifi) put(x, y + 1, RIGHT, &sedum_symbols, SYMBOL_WIFI, false), x -= 13;
    return x;
}

static void draw_bar(const sed_view *v)
{
    char text[64];
    snprintf(text, sizeof text, "%s%s%s", v->date, v->date[0] ? ", " : "", v->time);
    const lv_font_t *font =
        FITTING(text, draw_status(v, SED_WIDTH - MARGIN, 1) - 2 * MARGIN, &sedum_text_14, &sedum_text_12);
    put(MARGIN, 1, LEFT, font, text, false);
    put_box(0, 16, SED_WIDTH, 1, true);
}

// The corner of the turned picture that is nearest to a button. Buttons stay where they are, so labels move.
static void corner_of(const sed_view *v, int button, int *right, int *bottom)
{
    *right = layout.button[button].right, *bottom = layout.button[button].bottom;
    for (int i = 0; i < v->turned; i++) {
        int was_right = *right;
        *right = *bottom;
        *bottom = !was_right;
    }
}

// Each corner has one line: the job of a short press, then a dot and the job of holding.
// On Main, which has no bar, the battery and the radios stand between two labels, where there is room.
static void draw_labels(const sed_view *v)
{
    char text[2][2][80] = {{"", ""}, {"", ""}};
    for (int b = 0; b < SED_BTN_COUNT; b++) {
        int right, bottom;
        corner_of(v, b, &right, &bottom);
        const char *press = v->label[b].press, *hold = v->label[b].hold;
        snprintf(text[bottom][right], sizeof text[0][0], "%s%s%s%s", press, press[0] && hold[0] ? " " : "",
                 hold[0] ? "•" : "", hold);
    }
    bool status = !v->has_bar;
    for (int bottom = 0; bottom < 2; bottom++) {
        const char *left = text[bottom][0], *right = text[bottom][1];
        const lv_font_t *font = &sedum_text_14;
        int room = SED_WIDTH - 2 * MARGIN, needed = status ? status_width(v) + 12 : 6;
        if (width_of(font, left) + width_of(font, right) + needed > room) font = &sedum_text_12;
        int used = width_of(font, left) + width_of(font, right);
        bool here = status && (bottom || used + needed <= room);
        if (!here && status && width_of(&sedum_text_14, left) + width_of(&sedum_text_14, right) + 6 <= room)
            font = &sedum_text_14; // without the status there is room for the larger letters
        int y = bottom ? SED_HEIGHT - 1 - font->line_height : v->has_bar ? 19 : 1;
        put(MARGIN, y, LEFT, font, left, false);
        put(SED_WIDTH - MARGIN, y, RIGHT, font, right, false);
        if (!here) continue;
        int from = MARGIN + width_of(font, left), to = SED_WIDTH - MARGIN - width_of(font, right);
        draw_status(v, (from + to + status_width(v)) / 2, bottom ? SED_HEIGHT - 15 : 1);
        status = false;
    }
}

// From LVGL's buffer into the picture, turned clockwise.
static void copy_turned(const uint8_t *from, uint8_t *to, int turns)
{
    if (!turns) {
        memcpy(to, from, SED_PICTURE_BYTES);
        return;
    }
    memset(to, 0, SED_PICTURE_BYTES);
    for (int y = 0; y < SED_HEIGHT; y++) {
        for (int x = 0; x < SED_WIDTH; x++) {
            if (!(from[y * (SED_WIDTH / 8) + x / 8] & 0x80 >> x % 8)) continue;
            int px = x, py = y;
            for (int i = 0; i < turns; i++) {
                int was = px;
                px = SED_WIDTH - 1 - py;
                py = was;
            }
            to[py * (SED_WIDTH / 8) + px / 8] |= (uint8_t)(0x80 >> px % 8);
        }
    }
}

void sed_ui_draw(const sed_view *v, uint8_t *picture)
{
#ifdef SEDUM_UI_CHECK
    placed_count = faults = 0;
    fault_text[0] = 0;
#endif
    lv_obj_clean(lv_screen_active());
    if (v->has_bar) draw_bar(v);
    draw_labels(v);
    draw_screen(v);
    px_begin(NULL);
    if (!picture) {
        if (v->screen == SED_SCREEN_MAIN) draw_face(v); // only the checks
        return;
    }
    lv_obj_invalidate(lv_screen_active());
    lv_refr_now(display);
    check_memory(); // drawing takes some too
    uint8_t *drawn = buffer + 8;
    px_begin(drawn);
    if (v->screen == SED_SCREEN_MAIN) draw_face(v);
    copy_turned(drawn, picture, v->turned);
}
