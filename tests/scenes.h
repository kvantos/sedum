// Every screen in every state worth looking at. Used for pictures, labels, top bar and languages.
#pragma once

#include "device.h"

typedef struct {
    const char *name;
    void (*set_up)(void); // on a device started by scene_start()
} scene;

extern const scene scenes[];
extern const int scene_count;

void scene_start(const scene *s, sed_language language);
