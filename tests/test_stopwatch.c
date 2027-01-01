#include "device.h"

void setUp(void)
{
    dev_start(utc_ms(2027, 3, 3, 12, 0, 0));
    dev_app(SED_APP_STOPWATCH);
}
void tearDown(void) {}

static void test_exact_result(void)
{
    CHECK_TEXT("00:00.00", big);
    dev_press(PLUS);
    dev_time(61234 - 80);
    CHECK_TEXT("01:01", big);
    dev_press(PLUS);
    CHECK_TEXT("01:01.23", big);
}

static void test_moment_of_the_press_counts(void)
{
    int64_t t = dev.now;
    sed_event e = {.type = SED_EV_BUTTON, .at = t, .u.button = {PLUS, true}};
    sed_effects fx;
    sed_handle(&dev.s, &e, &fx);
    e.u.button.down = false, e.at = t + 50;
    sed_handle(&dev.s, &e, &fx);
    // The stop is handled only after a later time event.
    sed_handle(&dev.s, &(sed_event){.type = SED_EV_TIME, .at = t + 5400}, &fx);
    e.u.button.down = true, e.at = t + 5000;
    sed_handle(&dev.s, &e, &fx);
    TEST_ASSERT_EQUAL_INT64(5000, dev.s.stopwatch.collected);
}

static void test_continue_after_stop(void)
{
    dev_press(PLUS);
    dev_time(920);
    dev_press(PLUS);
    dev_time(3000);
    dev_press(PLUS);
    dev_time(500 - 80);
    dev_press(PLUS);
    CHECK_TEXT("00:01.50", big);
}

static void test_laps(void)
{
    dev_press(PLUS);
    for (int i = 0; i < 6; i++) {
        dev_time(1000 - 80);
        dev_press(MINUS);
    }
    CHECK_TEXT(" 6  00:01.00", row[0].left);
    CHECK_TEXT("00:06.00", row[0].right);
    CHECK_TEXT(" 3  00:01.00", row[3].left);
    dev_press(PLUS);
    dev_press(MINUS); // OLDER
    CHECK_TEXT(" 2  00:01.00", row[0].left);
    dev_press(MINUS);
    CHECK_TEXT(" 6  00:01.00", row[0].left);
}

static void test_full_list(void)
{
    dev_press(PLUS);
    dev_press_n(MINUS, 20);
    CHECK_TEXT("", below);
    dev_press(MINUS);
    TEST_ASSERT_EQUAL(20, dev.s.stopwatch.lap_count);
    CHECK_TEXT("The lap list is full", below);
    TEST_ASSERT_EQUAL(SED_SW_RUNNING, dev.s.stopwatch.state);
}

static void test_reset_only_when_stopped(void)
{
    dev_press(PLUS);
    dev_hold(MINUS, 2000); // only a lap
    TEST_ASSERT_EQUAL(SED_SW_RUNNING, dev.s.stopwatch.state);
    TEST_ASSERT_EQUAL(1, dev.s.stopwatch.lap_count);
    dev_press(PLUS);
    dev_hold(MINUS, 1000);
    CHECK_TEXT("00:00.00", big);
    TEST_ASSERT_EQUAL(0, dev.s.stopwatch.lap_count);
}

static void test_runs_in_other_apps(void)
{
    dev_press(PLUS);
    dev_press(FUNCT);
    sed_view v;
    dev_view(&v);
    TEST_ASSERT_TRUE(v.mark_stopwatch);
    TEST_ASSERT_EQUAL(SED_SLEEP_LIGHT, dev.fx.sleep);
    dev_time(HOUR);
    dev_app(SED_APP_STOPWATCH);
    sed_view_build(&dev.s, dev.now, &v);
    TEST_ASSERT_EQUAL_STRING("1:00:00", v.big);
}

static void test_running_stays_on_screen_and_stopped_returns(void)
{
    dev_press(PLUS);
    dev_time(HOUR);
    TEST_ASSERT_EQUAL(SED_APP_STOPWATCH, dev.s.nav.app);
    dev_press(PLUS);
    dev_time(2 * MINUTE);
    TEST_ASSERT_EQUAL(SED_APP_MAIN, dev.s.nav.app);
}

static void test_clock_change_does_not_matter(void)
{
    dev_press(PLUS);
    int64_t began = sed_steady(&dev.s, dev.now) - 80;
    dev_press(FUNCT);
    dev_hold(SET, 3100);
    dev_open_field("Time");
    dev_press_n(MINUS, 3);
    dev_press(SET);
    dev_press(SET);
    dev_press(FUNCT);
    dev_app(SED_APP_STOPWATCH);
    dev_down(PLUS);
    TEST_ASSERT_EQUAL_INT64(sed_steady(&dev.s, dev.now) - began, dev.s.stopwatch.collected);
    TEST_ASSERT_LESS_THAN(20 * SECOND, dev.s.stopwatch.collected);
}

static void test_draws_once_per_second(void)
{
    dev_press(PLUS);
    int draws = dev.draws;
    dev_time(30 * SECOND);
    TEST_ASSERT_EQUAL(draws + 30, dev.draws);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_exact_result);
    RUN_TEST(test_moment_of_the_press_counts);
    RUN_TEST(test_continue_after_stop);
    RUN_TEST(test_laps);
    RUN_TEST(test_full_list);
    RUN_TEST(test_reset_only_when_stopped);
    RUN_TEST(test_runs_in_other_apps);
    RUN_TEST(test_running_stays_on_screen_and_stopped_returns);
    RUN_TEST(test_clock_change_does_not_matter);
    RUN_TEST(test_draws_once_per_second);
    return UNITY_END();
}
