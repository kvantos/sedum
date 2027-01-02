// Shapes and texts straight into the black-and-white picture. Whole numbers only, so that the PC and the device draw
// the same. Angles are quarters of a degree, clockwise from the top.
#pragma once

#include "sedum/ui.h"

#define TURN 1440

// Where to draw. With NULL nothing is drawn.
void px_begin(uint8_t *picture);
void px_dot(int x, int y, bool black);
// Of a place on a circle around 0,0, in 1/16 dot.
int px_along_x(int angle, int radius);
int px_along_y(int angle, int radius);
int32_t px_sine(int angle); // 32768 = 1

typedef struct {
    int angle;
    int from, to;     // distance from the centre
    int width2, tip2; // in half dots, at the centre and at the far end
    bool flat;        // ends along the dots, for short ticks; otherwise square to the line
    bool black;
} px_ray_shape;

void px_ray(int cx, int cy, const px_ray_shape *r);
void px_disc(int cx, int cy, int radius, bool black);
void px_line(int x1, int y1, int x2, int y2, int width, bool black);
uint32_t px_next_character(const char *text, uint32_t *i);   // moves i behind it
void px_box(int x, int y, int right, int bottom, int round); // outline; round is 0 to 3
