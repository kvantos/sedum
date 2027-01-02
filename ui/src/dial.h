// Round things: clock faces with hands, and the moon. Drawn straight into the finished picture, over the texts.
#pragma once

#include "draw.h"

// The texts of a face with hands, placed with put().
void dial_texts(const sed_view *v);
// Ticks, hands and the small dial.
void dial_shapes(const sed_view *v, uint8_t *picture);
// The moon is in the upper right corner of every face, with one dot around it for each day of its month.
#define MOON_X 181
#define MOON_Y 34
void moon_text(const sed_view *v);
void moon_shape(const sed_view *v, uint8_t *picture);
