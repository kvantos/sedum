// Round things: clock faces with hands, and the moon. Drawn straight into the finished picture, over the texts.
#pragma once

#include "draw.h"

// The texts of a face with hands, placed with put().
void dial_texts(const sed_view *v);
// Ticks, hands and the small dial.
void dial_shapes(const sed_view *v, uint8_t *picture);
void moon_shape(const sed_view *v, uint8_t *picture);
