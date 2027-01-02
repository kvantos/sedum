// The part of each screen between the labels.
#include <stdio.h>
#include <string.h>

#include "draw.h"

#define MIDDLE (SED_WIDTH / 2)
#define INNER  (SED_WIDTH - 2 * MARGIN)
#define TOP    35  // below the bar and the upper labels
#define BOTTOM 184 // above the lower labels

#define TEXT_FONTS   &sedum_text_14, &sedum_text_12
#define NUMBER_FONTS &sedum_digits_56, &sedum_digits_40, &sedum_digits_32, &sedum_bold_24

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
    case SED_SCREEN_MAIN: break; // drawn by draw_face()
    case SED_SCREEN_CALENDAR: draw_calendar(v); break;
    case SED_SCREEN_LIST: draw_list(v); break;
    case SED_SCREEN_EDIT: draw_edit(v); break;
    case SED_SCREEN_BIG: draw_big(v); break;
    case SED_SCREEN_ALERT: draw_alert(v); break;
    case SED_SCREEN_CONFIRM: draw_confirm(v); break;
    }
}
