// Compares every scene with its approved picture in tests/screens/. After an intended change, look at the new pictures:
//   SEDUM_APPROVE=1 build-tests/test_screens && git diff --stat tests/screens
// To look at all screens in another language, such as 1 for Russian (the order is that of sed_language):
//   build-tests/test_screens 1 FOLDER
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

static void draw(const scene *s, sed_language language)
{
    sed_view v;
    scene_start(s, language);
    dev_view(&v);
    sed_ui_draw(&v, picture);
    for (int k = 0; k < SED_PICTURE_BYTES; k++) picture[k] = (uint8_t)~picture[k]; // PBM: 1 is black
}

static void test_pictures(void)
{
    bool approve = getenv("SEDUM_APPROVE");
    int different = 0;
    for (int i = 0; i < scene_count; i++) {
        draw(&scenes[i], SED_LANG_EN);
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

static void test_memory_is_enough(void)
{
    draw(&scenes[0], SED_LANG_EN); // the fault of the last drawing, but the most memory of all of them
    TEST_ASSERT_EQUAL_STRING("", sed_ui_fault_text());
    printf("LVGL needed %zu bytes\n", sed_ui_memory());
}

// However the picture is turned, a label is in the corner of its button.
static void test_labels_stay_beside_their_buttons(void)
{
    for (int turned = 0; turned < 4; turned++) {
        for (int b = 0; b < SED_BTN_COUNT; b++) {
            sed_view v = {.screen = SED_SCREEN_MAIN, .clock_unset = true, .moon = -1, .battery = -1};
            v.turned = (uint8_t)turned;
            snprintf(v.label[b].press, sizeof v.label[b].press, "WORD");
            sed_ui_draw(&v, picture);
            int black[2][2] = {{0}}; // [bottom][right], squares of 40 pixels in the corners of the device
            for (int y = 0; y < SED_HEIGHT; y++)
                for (int x = 0; x < SED_WIDTH; x++)
                    if ((x < 40 || x >= 160) && (y < 40 || y >= 160) && !(picture[y * 25 + x / 8] & 0x80 >> x % 8))
                        black[y >= 160][x >= 160]++;
            for (int k = 0; k < 4; k++) {
                bool here = layout.button[b].bottom == k / 2 && layout.button[b].right == k % 2;
                TEST_ASSERT_EQUAL(here, black[k / 2][k % 2] > 30);
            }
        }
    }
}

int main(int argc, char **argv)
{
    sed_ui_init(&layout);
    if (argc == 3) {
        for (int i = 0; i < scene_count; i++) {
            draw(&scenes[i], (sed_language)(atoi(argv[1]) % SED_LANGS));
            if (!file(&scenes[i], argv[2], "wb", picture)) return 1;
        }
        return 0;
    }
    UNITY_BEGIN();
    RUN_TEST(test_pictures);
    RUN_TEST(test_memory_is_enough);
    RUN_TEST(test_labels_stay_beside_their_buttons);
    return UNITY_END();
}
