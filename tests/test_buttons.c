#include "device.h"

void setUp(void) { dev_start(utc_ms(2027, 3, 3, 12, 0, 10)); }
void tearDown(void) {}

static void test_button_with_hold_job_acts_on_release(void)
{
    dev_down(FUNCT);
    TEST_ASSERT_EQUAL(SED_APP_ALARMS,
                      (dev_up(FUNCT), dev.s.nav.app)); // Main: FUNCT has no hold job, but the next app counts
    dev_down(FUNCT);
    dev_time(900);
    TEST_ASSERT_EQUAL(SED_APP_ALARMS, dev.s.nav.app);
    dev_up(FUNCT);
    TEST_ASSERT_EQUAL(SED_APP_TIMERS, dev.s.nav.app);
}

static void test_button_without_hold_job_acts_on_press(void)
{
    dev_app(SED_APP_STOPWATCH);
    dev_down(PLUS);
    TEST_ASSERT_EQUAL(SED_SW_RUNNING, dev.s.stopwatch.state);
    dev_time(5000);
    dev_up(PLUS);
    TEST_ASSERT_EQUAL(SED_SW_RUNNING, dev.s.stopwatch.state);
}

static void test_hold_acts_after_one_second_without_release(void)
{
    dev_app(SED_APP_TIMERS);
    dev_down(FUNCT);
    dev_time(999);
    TEST_ASSERT_EQUAL(SED_APP_TIMERS, dev.s.nav.app);
    dev_time(1);
    TEST_ASSERT_EQUAL(SED_APP_MAIN, dev.s.nav.app);
    dev_time(3000);
    dev_up(FUNCT); // does nothing more
    TEST_ASSERT_EQUAL(SED_APP_MAIN, dev.s.nav.app);
}

static void test_set_needs_three_seconds(void)
{
    dev_hold(SET, 2900);
    TEST_ASSERT_EQUAL(SED_MODE_VIEW, dev.s.nav.mode);
    dev_down(SET);
    dev_time(3000);
    TEST_ASSERT_EQUAL(SED_MODE_LIST, dev.s.nav.mode);
    dev_up(SET);
    TEST_ASSERT_EQUAL(SED_MODE_LIST, dev.s.nav.mode);
}

static void test_late_release_still_counts_as_hold(void)
{
    dev_app(SED_APP_TIMERS);
    dev_down(FUNCT);
    dev.now += 1500; // the device was busy, and the release is the next thing it hears
    dev_up(FUNCT);
    TEST_ASSERT_EQUAL(SED_APP_MAIN, dev.s.nav.app);
}

static void test_holding_plus_repeats_and_gets_faster(void)
{
    dev_hold(SET, 3100);
    dev_open_field("Time"); // the hour first
    dev_press(SET);         // then the minute, which is 0
    TEST_ASSERT_EQUAL(0, dev.s.nav.value[1]);
    dev_down(PLUS);
    TEST_ASSERT_EQUAL(1, dev.s.nav.value[1]);
    dev_time(499);
    TEST_ASSERT_EQUAL(1, dev.s.nav.value[1]);
    dev_time(1);
    TEST_ASSERT_EQUAL(2, dev.s.nav.value[1]);
    dev_time(9 * 150);
    TEST_ASSERT_EQUAL(11, dev.s.nav.value[1]);
    dev_time(2 * 150);
    TEST_ASSERT_EQUAL(21, dev.s.nav.value[1]); // now in steps of 5
    dev_up(PLUS);
    dev_time(2000);
    TEST_ASSERT_EQUAL(21, dev.s.nav.value[1]);
}

static void test_waking_press_does_its_job(void)
{
    dev_app(SED_APP_TIMERS);
    dev_time(30 * SECOND);
    TEST_ASSERT_EQUAL(SED_SLEEP_DEEP, dev.fx.sleep);
    dev_press(PLUS);
    TEST_ASSERT_EQUAL(SED_TIMER_RUNNING, dev.s.timer[0].state);
}

static void test_awake_while_pressed(void)
{
    dev_down(SET);
    TEST_ASSERT_EQUAL(SED_SLEEP_AWAKE, dev.fx.sleep);
    dev_up(SET);
    TEST_ASSERT_EQUAL(SED_SLEEP_DEEP, dev.fx.sleep);
}

static void test_two_buttons_at_once(void)
{
    dev_app(SED_APP_STOPWATCH);
    dev_down(PLUS);
    dev_down(MINUS); // LAP
    dev_up(PLUS);
    dev_up(MINUS);
    TEST_ASSERT_EQUAL(SED_SW_RUNNING, dev.s.stopwatch.state);
    TEST_ASSERT_EQUAL(1, dev.s.stopwatch.lap_count);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_button_with_hold_job_acts_on_release);
    RUN_TEST(test_button_without_hold_job_acts_on_press);
    RUN_TEST(test_hold_acts_after_one_second_without_release);
    RUN_TEST(test_set_needs_three_seconds);
    RUN_TEST(test_late_release_still_counts_as_hold);
    RUN_TEST(test_holding_plus_repeats_and_gets_faster);
    RUN_TEST(test_waking_press_does_its_job);
    RUN_TEST(test_awake_while_pressed);
    RUN_TEST(test_two_buttons_at_once);
    return UNITY_END();
}
