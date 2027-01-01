// The part of each screen between the labels.
#include <stdio.h>
#include <string.h>

#include "dial.h"

#define MIDDLE (SED_WIDTH / 2)
#define INNER  (SED_WIDTH - 2 * MARGIN)
#define TOP    35  // below the bar and the upper labels
#define BOTTOM 184 // above the lower labels

#define TEXT_FONTS   &sedum_text_14, &sedum_text_12
#define NUMBER_FONTS &sedum_digits_56, &sedum_digits_40, &sedum_digits_32, &sedum_bold_24

// Left and right text in one row, or in two if they are too long. Returns the height.
static int put_pair(int y, const char *left, const char *right)
{
    char both[160];
    snprintf(both, sizeof both, "%s  %s", left, right);
    const lv_font_t *font = FITTING(both, INNER, TEXT_FONTS);
    bool two_rows = width_of(font, both) > INNER;
    put(MARGIN, y, LEFT, font, left, false);
    if (two_rows) y += font->line_height;
    put(SED_WIDTH - MARGIN, y, RIGHT, font, right, false);
    return two_rows ? 2 * font->line_height + 2 : 16;
}

static int put_centered(int y, const char *text)
{
    const lv_font_t *font = FITTING(text, INNER, TEXT_FONTS);
    put(MIDDLE, y, CENTER, font, text, false);
    return 16;
}

// Small symbols in a lower corner, in rows of up to per_row. Returns the width of the lowest row.
static int draw_marks(const sed_view *v, side corner, int per_row)
{
    const struct {
        bool on;
        const char *symbol;
    } marks[] = {{v->mark_timer, SYMBOL_TIMER},
                 {v->mark_stopwatch, SYMBOL_STOPWATCH},
                 {v->mark_muted, SYMBOL_MUTED},
                 {v->mark_missed, SYMBOL_MISSED}};
    int n = 0;
    for (int i = 0; i < 4; i++) {
        if (!marks[i].on) continue;
        int from_edge = MARGIN + n % per_row * 15, y = BOTTOM - 13 - n / per_row * 13;
        put(corner == LEFT ? from_edge : SED_WIDTH - from_edge, y, corner, &sedum_symbols, marks[i].symbol, false);
        n++;
    }
    return (n < per_row ? n : per_row) * 15;
}

static void draw_digital(const sed_view *v)
{
    put(v->moon < 0 ? MIDDLE : 80, 15, CENTER, &sedum_digits_56, v->time, false);
    put(MOON_X, 53, CENTER, &sedum_bold_16, v->am_pm, false);
    moon_text(v);
    int y = 72;
    put(MIDDLE, y, CENTER, FITTING(v->date, INNER, &sedum_bold_16, TEXT_FONTS), v->date, false);
    y += 21;
    if (v->clock_unset) {
        y += put_wrapped(y, 60, &sedum_text_14, v->message) + 3;
    } else {
        y += put_pair(y, v->home, v->dst);
        char second[64];
        snprintf(second, sizeof second, "%s, %s", v->second_date, v->second_time);
        y += put_pair(y, v->second_name, second);
    }
    char climate[32];
    snprintf(climate, sizeof climate, "%s  %s", v->temperature, v->humidity);
    y += put_centered(y, climate);
    y += put_centered(y, v->alarm);
    int marks = draw_marks(v, RIGHT, 4);
    put(MARGIN, BOTTOM - 14, LEFT, FITTING(v->as_of, INNER - marks, TEXT_FONTS), v->as_of, false);
}

static void draw_main(const sed_view *v)
{
    if (v->face == SED_FACE_DIGITAL) {
        draw_digital(v);
        return;
    }
    dial_texts(v);
    moon_text(v);
    draw_marks(v, LEFT, 3);
}

// Today is inverted, and a day with an alarm has a bar below its number.
static void draw_calendar(const sed_view *v)
{
    const int column = INNER / 7, top = TOP + 30, row = 20;
    put(MIDDLE, TOP - 1, CENTER, &sedum_bold_16, v->title, false);
    for (int i = 0; i < 7; i++)
        put(MARGIN + i * column + column / 2, TOP + 16, CENTER, &sedum_text_12, v->column[i], false);
    for (int day = 1; day <= v->days; day++) {
        int place = v->first_column + day - 1, x = MARGIN + place % 7 * column, y = top + place / 7 * row;
        char text[12];
        snprintf(text, sizeof text, "%d", day);
        bool today = day == v->today;
        if (today) put_box(x + 2, y, column - 4, row - 1, true);
        put(x + column / 2, y + 1, CENTER, today ? &sedum_bold_16 : &sedum_text_14, text, today);
        if (v->alarm_days >> (day - 1) & 1) put_box(x + column / 2 - 6, y + 15, 12, 2, !today);
    }
}

static void put_row(const sed_view *v, int i, int y, int height)
{
    char both[160];
    const lv_font_t *fonts[] = {v->selected == i ? &sedum_bold_16 : &sedum_text_14, &sedum_text_12};
    snprintf(both, sizeof both, "%s %s", v->row[i].left, v->row[i].right);
    const lv_font_t *font = fitting(both, INNER - 2, fonts, 2);
    bool inverted = v->selected == i;
    if (inverted) put_box(0, y, SED_WIDTH, height, true);
    int text_y = y + (height - font->line_height) / 2;
    put(MARGIN + 1, text_y, LEFT, font, v->row[i].left, inverted);
    put(SED_WIDTH - MARGIN - 1, text_y, RIGHT, font, v->row[i].right, inverted);
}

static void draw_list(const sed_view *v)
{
    put(MIDDLE, TOP, CENTER, FITTING(v->title, INNER - 40, &sedum_bold_16, TEXT_FONTS), v->title, false);
    if (v->more_above) put(SED_WIDTH - MARGIN - 9, TOP, RIGHT, &sedum_text_14, "▲", false);
    if (v->more_below) put(SED_WIDTH - MARGIN, TOP, RIGHT, &sedum_text_14, "▼", false);
    for (int i = 0; i < v->rows; i++) put_row(v, i, TOP + 20 + i * 21, 20);
}

static bool only_digits(const char *text) { return text[strspn(text, "0123456789:.-/ AMP")] == 0; }

static void draw_edit(const sed_view *v)
{
    put(MIDDLE, TOP + 5, CENTER, &sedum_bold_16, v->title, false);
    const lv_font_t *font = only_digits(v->value)
                                ? FITTING(v->value, INNER, &sedum_digits_40, &sedum_digits_32)
                                : FITTING(v->value, INNER, &sedum_bold_24, &sedum_bold_16, &sedum_text_12);
    // The part being changed is inverted.
    char part[3][64];
    int from = v->mark_from, length = v->mark_length;
    snprintf(part[0], sizeof part[0], "%.*s", from, v->value);
    snprintf(part[1], sizeof part[1], "%.*s", length, v->value + from);
    snprintf(part[2], sizeof part[2], "%s", v->value + from + length);
    int x = MIDDLE - width_of(font, v->value) / 2, y = 95 - font->line_height / 2;
    for (int i = 0; i < 3; i++) {
        put(x, y, LEFT, font, part[i], i == 1);
        x += width_of(font, part[i]);
    }
    put_wrapped(132, BOTTOM - 132, &sedum_text_14, v->message);
}

static void draw_big(const sed_view *v)
{
    put(MIDDLE, TOP, CENTER, &sedum_bold_16, v->title, false);
    const lv_font_t *font = FITTING(v->big, INNER, NUMBER_FONTS);
    put(MIDDLE, 80 - font->line_height / 2, CENTER, font, v->big, false);
    put(MIDDLE, 108, CENTER, FITTING(v->below, INNER, TEXT_FONTS), v->below, false);
    for (int i = 0; i < v->rows; i++) put_row(v, i, 122 + i * (v->selected >= 0 ? 20 : 15), v->selected >= 0 ? 18 : 15);
}

static void draw_alert(const sed_view *v)
{
    put_box(0, 38, SED_WIDTH, 32, true);
    put(MIDDLE, 42, CENTER, &sedum_bold_24, v->title, true);
    const lv_font_t *font = FITTING(v->big, INNER, NUMBER_FONTS);
    put(MIDDLE, 110 - font->line_height / 2, CENTER, font, v->big, false);
    put(MIDDLE, 150, CENTER, FITTING(v->below, INNER, &sedum_bold_16, TEXT_FONTS), v->below, false);
}

static void draw_confirm(const sed_view *v)
{
    int y = 55;
    y += put_wrapped(y, 48, &sedum_bold_16, v->title) + 12;
    put_wrapped(y, BOTTOM - y, &sedum_text_14, v->message);
}

void draw_screen(const sed_view *v)
{
    switch (v->screen) {
    case SED_SCREEN_MAIN: draw_main(v); break;
    case SED_SCREEN_CALENDAR: draw_calendar(v); break;
    case SED_SCREEN_LIST: draw_list(v); break;
    case SED_SCREEN_EDIT: draw_edit(v); break;
    case SED_SCREEN_BIG: draw_big(v); break;
    case SED_SCREEN_ALERT: draw_alert(v); break;
    case SED_SCREEN_CONFIRM: draw_confirm(v); break;
    }
}
