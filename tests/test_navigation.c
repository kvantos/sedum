#include "device.h"

void setUp(void) { dev_start(utc_ms(2027, 3, 3, 12, 0, 0)); }
void tearDown(void) {}

static void test_app_order(void)
{
    static const sed_app order[] = {SED_APP_ALARMS, SED_APP_TIMERS, SED_APP_STOPWATCH, SED_APP_MAIN};
    for (int i = 0; i < 4; i++) {
        dev_press(FUNCT);
        TEST_ASSERT_EQUAL(order[i], dev.s.nav.app);
    }
}

static void test_holding_funct_returns_to_main(void)
{
    for (int app = SED_APP_ALARMS; app < SED_APPS; app++) {
        dev_app((sed_app)app);
        dev_hold(FUNCT, 1000);
        TEST_ASSERT_EQUAL(SED_APP_MAIN, dev.s.nav.app);
    }
}

static void test_two_minutes_without_a_press(void)
{
    for (int app = SED_APP_ALARMS; app < SED_APPS; app++) {
        dev_app((sed_app)app);
        dev_time(2 * MINUTE - SECOND);
        TEST_ASSERT_EQUAL(app, dev.s.nav.app);
        dev_time(SECOND);
        TEST_ASSERT_EQUAL(SED_APP_MAIN, dev.s.nav.app);
    }
}

static void test_set_opens_the_settings_of_the_current_app(void)
{
    static const char *const titles[] = {"Settings", "Alarm settings", "Timer settings"};
    for (int app = SED_APP_MAIN; app < SED_APP_STOPWATCH; app++) {
        dev_app((sed_app)app);
        dev_hold(SET, 3000);
        CHECK_TEXT(titles[app], title);
        dev_press(FUNCT);
        TEST_ASSERT_EQUAL(app, dev.s.nav.app);
        TEST_ASSERT_EQUAL(SED_MODE_VIEW, dev.s.nav.mode);
    }
    dev_app(SED_APP_STOPWATCH);
    dev_hold(SET, 4000);
    TEST_ASSERT_EQUAL(SED_MODE_VIEW, dev.s.nav.mode);
}

static void test_plus_and_minus_do_nothing_on_main(void)
{
    sed_state before = dev.s;
    int draws = dev.draws;
    dev_press(PLUS);
    dev_press(MINUS);
    TEST_ASSERT_EQUAL(draws, dev.draws);
    TEST_ASSERT_EQUAL_MEMORY(&before.clock, &dev.s.clock, sizeof before.clock);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_app_order);
    RUN_TEST(test_holding_funct_returns_to_main);
    RUN_TEST(test_two_minutes_without_a_press);
    RUN_TEST(test_set_opens_the_settings_of_the_current_app);
    RUN_TEST(test_plus_and_minus_do_nothing_on_main);
    return UNITY_END();
}
