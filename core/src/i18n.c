#include "sedum/i18n.h"

#include <string.h>

#include "sedum/sedum.h"

const char *sed_tr(uint8_t language, const char *text)
{
    if (language < SED_LANGS) {
        int lo = 0, hi = sed_translation_count[language] - 1;
        while (lo <= hi) {
            int mid = (lo + hi) / 2;
            int c = strcmp(text, sed_translations[language][mid].id);
            if (c == 0) return sed_translations[language][mid].text;
            if (c < 0) hi = mid - 1;
            else lo = mid + 1;
        }
    }
    const char *after = strchr(text, SED_CTX[0]);
    return after ? after + 1 : text;
}

const char *sed_language_name(uint8_t language)
{
    static const char *const names[SED_LANGS] = {"English", "Русский", "Français", "Español", "Deutsch"};
    return names[language < SED_LANGS ? language : 0];
}
