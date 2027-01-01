// Where the buttons are, as on the first board: FUNCT and SET on the left, + and − on the right.
#pragma once

#include "sedum/ui.h"

static const sed_layout layout = {.button = {[SED_BTN_FUNCT] = {.right = false, .bottom = false},
                                             [SED_BTN_SET] = {.right = false, .bottom = true},
                                             [SED_BTN_PLUS] = {.right = true, .bottom = false},
                                             [SED_BTN_MINUS] = {.right = true, .bottom = true}}};
