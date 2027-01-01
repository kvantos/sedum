// Small helpers for placing text. Everything on the screen goes through put().
#pragma once

#include "fonts.h"
#include "sedum/ui.h"

#define MARGIN 2

typedef enum { LEFT, CENTER, RIGHT } side;

int width_of(const lv_font_t *font, const char *text);
// x is the left edge, center or right edge of the text. Inverted means white on black.
void put(int x, int y, side align, const lv_font_t *font, const char *text, bool inverted);
// Several lines within the whole width; returns their height.
int put_wrapped(int y, int max_height, const lv_font_t *font, const char *text);
void put_box(int x, int y, int w, int h, bool black);
// The same as put(), but at once into the picture of pixels.h, over everything drawn before. For faces.
void paint(int x, int y, side align, const lv_font_t *font, const char *text, bool inverted);
void px_text(int x, int y, const lv_font_t *font, const char *text, bool black); // in pixels.c
// The first of the fonts in which the text fits, or the last one.
const lv_font_t *fitting(const char *text, int width, const lv_font_t *const fonts[], int count);
#define FITTING(text, width, ...)                                                                                      \
    fitting(text, width, (const lv_font_t *const[]){__VA_ARGS__},                                                      \
            sizeof((const lv_font_t *const[]){__VA_ARGS__}) / sizeof(lv_font_t *))

void draw_screen(const sed_view *v);
void draw_face(const sed_view *v);

// Names the place in a layout file in messages about the texts that follow.
#ifdef SEDUM_UI_CHECK
void check_source(const char *file_and_line);
#else
#define check_source(file_and_line) ((void)0)
#endif
