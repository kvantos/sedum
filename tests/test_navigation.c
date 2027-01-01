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

static void test_plus_turns_the_picture(void)
{
    for (int i = 1; i <= 4; i++) {
        dev_press(PLUS);
        sed_view v;
        dev_view(&v);
        TEST_ASSERT_EQUAL(i % 4, v.turned);
    }
    dev_press_n(PLUS, 3);
    dev_app(SED_APP_TIMERS); // every screen is turned
    sed_view v;
    dev_view(&v);
    TEST_ASSERT_EQUAL(3, v.turned);
    dev_restart(false, HOUR);
    TEST_ASSERT_EQUAL(3, dev.s.device.turned);
}

static void test_minus_shows_and_hides_information(void)
{
    sed_view v;
    dev_press(MINUS);
    dev_view(&v);
    TEST_ASSERT_TRUE(v.info);
    CHECK_TEXT("BACK", label[MINUS].press);
    dev_press(MINUS);
    dev_view(&v);
    TEST_ASSERT_FALSE(v.info);

    dev_press(MINUS);
    dev_time(2 * MINUTE - 1000);
    TEST_ASSERT_TRUE(dev.s.nav.info);
    int draws = dev.draws;
    dev_time(1000); // nobody pressed anything for 2 minutes
    TEST_ASSERT_FALSE(dev.s.nav.info);
    TEST_ASSERT_GREATER_THAN(draws, dev.draws);

    dev_press(MINUS);
    dev_press(FUNCT);
    dev_hold(FUNCT, 1100);
    TEST_ASSERT_EQUAL(SED_APP_MAIN, dev.s.nav.app);
    TEST_ASSERT_FALSE(dev.s.nav.info);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_app_order);
    RUN_TEST(test_holding_funct_returns_to_main);
    RUN_TEST(test_two_minutes_without_a_press);
    RUN_TEST(test_set_opens_the_settings_of_the_current_app);
    RUN_TEST(test_plus_turns_the_picture);
    RUN_TEST(test_minus_shows_and_hides_information);
    return UNITY_END();
}
