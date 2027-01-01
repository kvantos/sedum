// Draws a view into a 200x200 picture with 1 bit per pixel: 25 bytes per line, leftmost pixel in the highest bit, 1 =
// white.
#pragma once

#include <stddef.h>

#include "sedum/view.h"

#define SED_WIDTH         200
#define SED_HEIGHT        200
#define SED_PICTURE_BYTES (SED_WIDTH / 8 * SED_HEIGHT)

// The corner of the screen nearest to each button, where its label belongs.
typedef struct {
    struct {
        bool right, bottom;
    } button[SED_BTN_COUNT];
} sed_layout;

void sed_ui_init(const sed_layout *layout);
// Without a picture, only the places of the texts are worked out, which is enough for the checks below.
void sed_ui_draw(const sed_view *v, uint8_t *picture);

#ifdef SEDUM_UI_CHECK
// For tests: texts of the last drawing that were cut off, overlapped another one or had a missing character.
int sed_ui_faults(void);
size_t sed_ui_memory(void); // the most that LVGL has needed
const char *sed_ui_fault_text(void);
#endif
