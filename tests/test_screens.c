// Compares every scene with its approved picture in tests/screens/. After an intended change, look at the new pictures:
//   SEDUM_APPROVE=1 build-tests/test_screens && git diff --stat tests/screens
#include <stdio.h>
#include <stdlib.h>

#include "layout.h"
#include "scenes.h"

void setUp(void) {}
void tearDown(void) {}

static uint8_t picture[SED_PICTURE_BYTES];

static bool file(const scene *s, const char *folder, const char *mode, uint8_t *data)
{
    char path[512], header[16] = "";
    snprintf(path, sizeof path, "%s/%s.pbm", folder, s->name);
    FILE *f = fopen(path, mode);
    if (!f) return false;
    bool ok;
    if (mode[0] == 'w') {
        fprintf(f, "P4\n200 200\n");
        ok = fwrite(data, 1, SED_PICTURE_BYTES, f) == SED_PICTURE_BYTES;
    } else {
        ok = fread(header, 1, 11, f) == 11 && fread(data, 1, SED_PICTURE_BYTES, f) == SED_PICTURE_BYTES;
    }
    fclose(f);
    return ok;
}

static void test_pictures(void)
{
    bool approve = getenv("SEDUM_APPROVE");
    int different = 0;
    for (int i = 0; i < scene_count; i++) {
        sed_view v;
        scene_start(&scenes[i], SED_LANG_EN);
        dev_view(&v);
        sed_ui_draw(&v, picture);
        for (int k = 0; k < SED_PICTURE_BYTES; k++) picture[k] = (uint8_t)~picture[k]; // PBM: 1 is black
        uint8_t approved[SED_PICTURE_BYTES];
        if (file(&scenes[i], SCREENS_DIR, "rb", approved) && memcmp(approved, picture, sizeof approved) == 0) continue;
        if (approve) {
            TEST_ASSERT_TRUE(file(&scenes[i], SCREENS_DIR, "wb", picture));
            continue;
        }
        file(&scenes[i], ".", "wb", picture); // for looking at, in the build folder
        printf("%s differs from its approved picture\n", scenes[i].name);
        different++;
    }
    TEST_ASSERT_EQUAL(0, different);
}

int main(void)
{
    UNITY_BEGIN();
    sed_ui_init(&layout);
    RUN_TEST(test_pictures);
    return UNITY_END();
}
