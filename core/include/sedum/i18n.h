// Screen text. The code holds English; po/*.po hold the translations (see po/README.md).
#pragma once

#include <stdint.h>

// C_() gives a word a context, for words that translate differently in different places.
#define SED_CTX        "\004"
#define N_(text)       text
#define NC_(ctx, text) ctx SED_CTX text

// The translation, or the English text if there is none.
const char *sed_tr(uint8_t language, const char *text);

// The name of a language in that language.
const char *sed_language_name(uint8_t language);

typedef struct {
    const char *id, *text;
} sed_translation;

// Generated from po/*.po during the build, sorted by id.
extern const sed_translation *const sed_translations[];
extern const uint16_t sed_translation_count[];
