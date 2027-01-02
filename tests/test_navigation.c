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

static void test_plus_shows_the_calendar(void)
{
    dev_press(PLUS);
    CHECK_TEXT("March 2027", title);
    sed_view v;
    dev_view(&v);
    TEST_ASSERT_TRUE(v.has_bar);
    TEST_ASSERT_EQUAL(3, v.today);
    TEST_ASSERT_EQUAL(31, v.days);
    TEST_ASSERT_EQUAL(0, v.first_column); // a Monday
    TEST_ASSERT_EQUAL_STRING("Mon", v.column[0]);
    dev.s.clock.week_from_sunday = true;
    dev_view(&v);
    TEST_ASSERT_EQUAL(1, v.first_column);
    TEST_ASSERT_EQUAL_STRING("Sun", v.column[0]);

    dev_press(PLUS);
    CHECK_TEXT("April 2027", title);
    dev_press_n(MINUS, 4);
    CHECK_TEXT("December 2026", title);
    dev_view(&v);
    TEST_ASSERT_EQUAL(0, v.today);
    dev_press(SET); // nothing to refresh here
    CHECK_TEXT("December 2026", title);
    dev_press(FUNCT); // BACK, not the next app
    TEST_ASSERT_EQUAL(SED_APP_MAIN, dev.s.nav.app);
    TEST_ASSERT_EQUAL(SED_LOOK_FACE, dev.s.nav.look);
}

static void test_calendar_details(void)
{
    dev.s.device.update_interval = SED_UPDATE_MANUAL;
    dev_press(PLUS);
    int draws = dev.draws;
    dev_time(MINUTE); // its bar shows the time, so it follows every minute
    TEST_ASSERT_EQUAL(draws + 1, dev.draws);
    dev_time(MINUTE);
    TEST_ASSERT_EQUAL(SED_LOOK_FACE, dev.s.nav.look); // 2 minutes without a press
    dev_press(PLUS);
    dev.s.nav.month = SED_YEAR_MAX * 12 + 11;
    CHECK_TEXT("", label[PLUS].press);
    dev_press(PLUS);
    CHECK_TEXT("December 2099", title);
    dev_start_unset();
    CHECK_TEXT("", label[PLUS].press);
    dev_press(PLUS);
    TEST_ASSERT_EQUAL(SED_LOOK_FACE, dev.s.nav.look);
}

static void test_rotation_is_a_setting(void)
{
    dev_hold(SET, 3100);
    dev_open_field("Rotation");
    CHECK_TEXT("0°", value);
    dev_press(MINUS);
    CHECK_TEXT("270°", value);
    sed_view v;
    dev_view(&v);
    TEST_ASSERT_EQUAL(0, v.turned); // only when it is set
    dev_press(SET);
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
    TEST_ASSERT_EQUAL(SED_LOOK_INFO, dev.s.nav.look);
    int draws = dev.draws;
    dev_time(1000); // nobody pressed anything for 2 minutes
    TEST_ASSERT_EQUAL(SED_LOOK_FACE, dev.s.nav.look);
    TEST_ASSERT_GREATER_THAN(draws, dev.draws);

    dev_press(MINUS);
    dev_press(FUNCT);
    dev_hold(FUNCT, 1100);
    TEST_ASSERT_EQUAL(SED_APP_MAIN, dev.s.nav.app);
    TEST_ASSERT_EQUAL(SED_LOOK_FACE, dev.s.nav.look);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_app_order);
    RUN_TEST(test_holding_funct_returns_to_main);
    RUN_TEST(test_two_minutes_without_a_press);
    RUN_TEST(test_set_opens_the_settings_of_the_current_app);
    RUN_TEST(test_plus_shows_the_calendar);
    RUN_TEST(test_calendar_details);
    RUN_TEST(test_rotation_is_a_setting);
    RUN_TEST(test_minus_shows_and_hides_information);
    return UNITY_END();
}
