// The faces of Main as the settings know them. tools/gen_faces.py writes the list from ui/faces/*.toml.
#pragma once

#include <stdint.h>

typedef struct {
    uint8_t number; // stored with the settings; 0 always exists and is the first
    const char *name;
} sed_face;

extern const sed_face sed_faces[];
extern const int sed_face_count;
