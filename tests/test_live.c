// The simulator shows a changed layout file, and keeps the last good look after a mistake.
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "device.h"
#include "layout.h"
#include "live.h"
#include "sedum/ui.h"

static char folder[] = "/tmp/sedum-live-XXXXXX";
static uint8_t before[SED_PICTURE_BYTES], after[SED_PICTURE_BYTES];

void setUp(void)
{
    dev_start(utc_ms(2027, 1, 1, 13, 35, 0));
    dev.s.clock.face = NUMBER_HANDS_12;
}
void tearDown(void) {}

static void shell(const char *command)
{
    char line[400];
    snprintf(line, sizeof line, "cd %s && %s", folder, command);
    TEST_ASSERT_EQUAL(0, system(line));
}

static void draw(uint8_t *picture)
{
    sed_view v;
    dev_view(&v);
    sed_ui_draw(&v, picture);
}

// Looks a few times, as the simulator does.
static bool loads(void)
{
    for (int i = 0; i < 3; i++)
        if (live_faces(folder)) return true;
    return false;
}

static void test_saved_change_is_shown(void)
{
    draw(before);
    TEST_ASSERT_TRUE(loads()); // as they are when the simulator starts
    draw(after);
    TEST_ASSERT_EQUAL_MEMORY(before, after, sizeof before);
    TEST_ASSERT_FALSE(loads()); // nothing was saved
    shell("sed -i 's/length = 73/length = 50/' hands_12.toml");
    TEST_ASSERT_TRUE(loads());
    draw(after);
    TEST_ASSERT_TRUE(memcmp(before, after, sizeof before));
}

static void test_shared_part_is_watched_too(void)
{
    draw(before);
    shell("sed -i 's/radius = 12/radius = 9/' parts/moon.toml");
    TEST_ASSERT_TRUE(loads());
    draw(after);
    TEST_ASSERT_TRUE(memcmp(before, after, sizeof before));
}

static void test_last_good_look_stays_after_a_mistake(void)
{
    draw(before);
    shell("sed -i 's/length = 50/lenght = 50/' hands_12.toml");
    TEST_ASSERT_FALSE(loads());
    draw(after);
    TEST_ASSERT_EQUAL_MEMORY(before, after, sizeof before);
    shell("sed -i 's/lenght = 50/length = 60/' hands_12.toml");
    TEST_ASSERT_TRUE(loads());
}

static void test_new_face_waits_for_the_build(void)
{
    shell("sed 's/number = 4/number = 99/; s/One hand, 24 h/Mine/' one_hand_24.toml > mine.toml");
    TEST_ASSERT_TRUE(loads());
    dev.s.clock.face = 99;
    CHECK_TEXT("13:35", time);
    sed_view v;
    dev_view(&v);
    TEST_ASSERT_EQUAL(NUMBER_DIGITAL, v.face); // the settings do not know it yet
}

static void test_end_returns_to_the_built_faces(void)
{
    live_end();
    draw(after);
    shell("cp " FACES_DIR "/hands_12.toml . && cp " FACES_DIR "/parts/moon.toml parts && rm mine.toml");
    TEST_ASSERT_TRUE(loads());
    draw(before);
    TEST_ASSERT_EQUAL_MEMORY(before, after, sizeof before);
    live_end();
}

int main(void)
{
    sed_ui_init(&layout);
    if (!mkdtemp(folder)) return 1;
    UNITY_BEGIN();
    shell("cp -r " FACES_DIR "/. .");
    RUN_TEST(test_saved_change_is_shown);
    RUN_TEST(test_shared_part_is_watched_too);
    RUN_TEST(test_last_good_look_stays_after_a_mistake);
    RUN_TEST(test_new_face_waits_for_the_build);
    RUN_TEST(test_end_returns_to_the_built_faces);
    shell("rm -r parts *.toml README.md");
    rmdir(folder);
    return UNITY_END();
}
