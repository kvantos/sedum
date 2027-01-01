// Shows a saved change of a layout file without a build.
#pragma once

#include <stdbool.h>

// To be called a few times a second. True if the faces are new and Main has to be drawn again. After a mistake, which
// is printed, the last good faces stay.
bool live_faces(const char *folder);
void live_end(void); // back to the faces of the build
