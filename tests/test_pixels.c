// Lines and circles look even: research R1 of feature 002.
#include "pixels.h"
#include "unity.h"

static uint8_t picture[SED_PICTURE_BYTES];

void setUp(void)
{
    for (int i = 0; i < SED_PICTURE_BYTES; i++) picture[i] = 0xFF;
    px_begin(picture);
}
void tearDown(void) {}

static bool black(int x, int y) { return !(picture[y * 25 + x / 8] & 0x80 >> x % 8); }

static void ray(int angle, int from, int to, int width, int tip, bool flat)
{
    px_ray(100, 100, &(px_ray_shape){angle, from, to, 2 * width, 2 * tip, flat, true});
}

static void check_mirrored(bool diagonally)
{
    for (int y = -95; y <= 95; y++)
        for (int x = -95; x <= 95; x++) {
            bool b = black(100 + x, 100 + y);
            TEST_ASSERT_EQUAL(b, black(100 - x, 100 + y));
            TEST_ASSERT_EQUAL(b, black(100 + x, 100 - y));
            if (diagonally) TEST_ASSERT_EQUAL(b, black(100 + y, 100 + x));
        }
}

static void test_dial_looks_the_same_from_every_side(void)
{
    for (int m = 0; m < 60; m++) ray(m * 24, m % 5 ? 77 : 72, 80, m % 5 ? 1 : 3, m % 5 ? 1 : 3, true);
    check_mirrored(true);
    setUp();
    for (int a = 0; a < 24; a++) ray(a * 60, 10, 60, 7, 3, false);
    check_mirrored(false); // a wide line at 45 degrees has ends that differ a little
}

// In every row between its ends a line has the same number of dots, without a gap.
static void test_width_does_not_change_along_a_line(void)
{
    for (int angle = -180; angle <= 180; angle += 7) {
        for (int width = 1; width <= 7; width++) {
            setUp();
            ray(angle, 0, 80, width, width, false);
            int expected = 0;
            for (int y = 90; y > 60; y--) {
                int count = 0, first = 200, last = 0;
                for (int x = 0; x < 200; x++)
                    if (black(x, y)) count++, first = x < first ? x : first, last = x;
                if (!expected) expected = count;
                TEST_ASSERT_GREATER_THAN(0, count);
                TEST_ASSERT_EQUAL(expected, count);
                TEST_ASSERT_EQUAL(count, last - first + 1);
            }
        }
    }
}

static void test_circle_has_no_single_dots_at_its_sides(void)
{
    for (int r = 2; r <= 40; r++) {
        setUp();
        px_disc(100, 100, r, true);
        TEST_ASSERT_TRUE(black(100 - r, 100) && black(100 - r, 101) && black(100 - r, 99));
        TEST_ASSERT_FALSE(black(100 - r - 1, 100) || black(100, 100 - r - 1));
    }
}

static void test_nothing_is_drawn_outside_or_without_a_picture(void)
{
    px_dot(-1, 0, true), px_dot(200, 0, true), px_dot(0, 200, true);
    px_disc(0, 0, 250, true); // over every edge
    TEST_ASSERT_TRUE(black(199, 120));
    px_begin(NULL);
    px_disc(100, 100, 50, false);
    TEST_ASSERT_TRUE(black(100, 100));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_dial_looks_the_same_from_every_side);
    RUN_TEST(test_width_does_not_change_along_a_line);
    RUN_TEST(test_circle_has_no_single_dots_at_its_sides);
    RUN_TEST(test_nothing_is_drawn_outside_or_without_a_picture);
    return UNITY_END();
}
