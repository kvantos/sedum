#include "device.h"

void setUp(void)
{
    dev_start(utc_ms(2027, 3, 3, 12, 0, 0));
    dev_app(SED_APP_TIMERS);
}
void tearDown(void) {}

static void test_three_at_once_in_the_background(void)
{
    int64_t started[3];
    for (int i = 0; i < 3; i++) {
        started[i] = dev.now;
        dev_press(PLUS);
        dev_press(MINUS);
    }
    dev_hold(FUNCT, 1100);
    sed_view v;
    dev_view(&v);
    TEST_ASSERT_TRUE(v.mark_timer);
    const int minutes[] = {1, 5, 10};
    for (int i = 0; i < 3; i++) {
        dev_until(started[i] + minutes[i] * MINUTE - 1);
        TEST_ASSERT_EQUAL(i, dev.sounds);
        dev_time(1);
        TEST_ASSERT_EQUAL(i + 1, dev.sounds);
        TEST_ASSERT_EQUAL(SED_SOUND_TIMER, dev.sound);
        CHECK_TEXT(i == 0 ? "Timer 1" : i == 1 ? "Timer 2" : "Timer 3", title);
        dev_press(SET);
    }
}

static void test_pause_and_reset(void)
{
    dev_press(PLUS);
    dev_time(20 * SECOND - 80);
    CHECK_TEXT("00:00:40", big);
    dev_press(PLUS);
    dev_time(50 * SECOND);
    CHECK_TEXT("00:00:40", big);
    dev_press(PLUS);
    dev_time(10 * SECOND - 80);
    CHECK_TEXT("00:00:30", big);
    dev_hold(MINUS, 1000);
    CHECK_TEXT("00:01:00", big);
    TEST_ASSERT_EQUAL(SED_TIMER_READY, dev.s.timer[0].state);
    dev_time(5 * MINUTE);
    TEST_ASSERT_EQUAL(0, dev.sounds);
}

static void test_screen_counts_every_second(void)
{
    dev_press(PLUS);
    int draws = dev.draws;
    dev_time(10 * SECOND);
    TEST_ASSERT_EQUAL(draws + 10, dev.draws);
    TEST_ASSERT_EQUAL(SED_SLEEP_DEEP, dev.fx.sleep);
}

static void test_length_for_this_use_only(void)
{
    dev_press(SET); // EDIT
    dev_press(SET); // hours
    dev_press_n(PLUS, 2);
    dev_press(SET); // minutes: 3
    dev_press_n(MINUS, 5);
    dev_press(SET); // seconds: 55
    CHECK_TEXT("00:03:55", big);
    TEST_ASSERT_EQUAL(60, dev.s.timer[0].default_s);
    dev_hold(MINUS, 1000);
    CHECK_TEXT("00:01:00", big);
}

static void test_default_length(void)
{
    dev_hold(SET, 3100);
    dev_open_field("Timer 2");
    dev_press(SET);
    dev_press_n(PLUS, 1);
    dev_press(SET);
    dev_press(SET);
    TEST_ASSERT_EQUAL(360, dev.s.timer[1].default_s);
    TEST_ASSERT_EQUAL(360, dev.s.timer[1].length_s);
    dev_restart(false, HOUR);
    TEST_ASSERT_EQUAL(360, dev.s.timer[1].default_s);
}

static void test_zero_becomes_one_second(void)
{
    dev_press(SET);
    dev_press(SET);
    dev_press(MINUS); // 0 minutes
    dev_press(SET);
    dev_press(SET);
    CHECK_TEXT("00:00:01", big);
}

static void test_clock_change_does_not_matter(void)
{
    int64_t left = 10 * MINUTE;
    dev_press_n(MINUS, 2);
    dev_down(PLUS);
    dev_up(PLUS);
    dev_hold(FUNCT, 1000), left -= 1000;
    dev_hold(SET, 3000), left -= 3000;
    dev_down(SET), dev_up(SET); // Time
    dev_down(PLUS), dev_up(PLUS);
    dev_down(SET), dev_up(SET);
    dev_down(PLUS), dev_up(PLUS);
    dev_down(SET), dev_up(SET);
    TEST_ASSERT_TRUE(dev.now > utc_ms(2027, 3, 3, 13, 0, 0));
    dev_time(left - 1);
    TEST_ASSERT_EQUAL(0, dev.sounds);
    dev_time(1);
    TEST_ASSERT_EQUAL(1, dev.sounds);
}

static void test_timer_ended_during_a_restart(void)
{
    dev_press(PLUS);
    dev_restart(true, 3 * MINUTE);
    TEST_ASSERT_EQUAL(SED_SOUND_TIMER, dev.sound);
}

static void test_timer_continues_after_a_restart(void)
{
    dev_press_n(MINUS, 1);
    int64_t end = dev.now + 5 * MINUTE;
    dev_press(PLUS);
    dev_restart(true, 20 * SECOND);
    dev_until(end - 1);
    TEST_ASSERT_EQUAL(0, dev.sounds);
    dev_time(1);
    TEST_ASSERT_EQUAL(1, dev.sounds);
}

static void test_timer_can_be_snoozed(void)
{
    dev_press(PLUS);
    dev_time(MINUTE);
    dev_press(PLUS);
    TEST_ASSERT_EQUAL(SED_SOUND_STOP, dev.sound);
    dev_time(10 * MINUTE);
    TEST_ASSERT_EQUAL(2, dev.sounds);
}

static void test_returns_to_main_after_two_minutes(void)
{
    dev_press(MINUS);
    dev_time(2 * MINUTE - 81);
    TEST_ASSERT_EQUAL(SED_APP_TIMERS, dev.s.nav.app);
    dev_time(100);
    TEST_ASSERT_EQUAL(SED_APP_MAIN, dev.s.nav.app);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_three_at_once_in_the_background);
    RUN_TEST(test_pause_and_reset);
    RUN_TEST(test_screen_counts_every_second);
    RUN_TEST(test_length_for_this_use_only);
    RUN_TEST(test_default_length);
    RUN_TEST(test_zero_becomes_one_second);
    RUN_TEST(test_clock_change_does_not_matter);
    RUN_TEST(test_timer_ended_during_a_restart);
    RUN_TEST(test_timer_continues_after_a_restart);
    RUN_TEST(test_timer_can_be_snoozed);
    RUN_TEST(test_returns_to_main_after_two_minutes);
    return UNITY_END();
}
