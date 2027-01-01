#include "scenes.h"

void setUp(void) { dev_start(utc_ms(2027, 1, 1, 12, 0, 0)); }
void tearDown(void) {}

static void test_on_every_screen_except_main(void)
{
    for (int i = 0; i < scene_count; i++) {
        sed_view v;
        scene_start(&scenes[i], SED_LANG_EN);
        dev_view(&v);
        TEST_ASSERT_EQUAL_MESSAGE(v.screen != SED_SCREEN_MAIN, v.has_bar, scenes[i].name);
        TEST_ASSERT_TRUE_MESSAGE(v.time[0], scenes[i].name);
    }
}

static void test_minute_changes_during_the_stopwatch(void)
{
    dev_app(SED_APP_STOPWATCH);
    dev_press(PLUS);
    dev_until(utc_ms(2027, 1, 1, 12, 7, 0));
    CHECK_TEXT("12:07", time);
    TEST_ASSERT_EQUAL_INT64(utc_ms(2027, 1, 1, 12, 7, 0) / 1000, dev.s.status.drawn_at);
}

static void test_unset_clock(void)
{
    dev_start_unset();
    dev_app(SED_APP_TIMERS);
    CHECK_TEXT("--:--", time);
    CHECK_TEXT("", date);
}

static void test_battery(void)
{
    sed_view v;
    dev_app(SED_APP_ALARMS);
    dev_view(&v);
    TEST_ASSERT_EQUAL(-1, v.battery); // not measured: nothing shown
    dev_send((sed_event){.type = SED_EV_BATTERY, .u.battery = {true, 12}});
    dev_view(&v);
    TEST_ASSERT_EQUAL(12, v.battery);
    TEST_ASSERT_TRUE(v.battery_low);
}

static void test_radio_symbols_only_while_on(void)
{
    sed_view v;
    for (int app = 0; app < SED_APPS; app++) {
        dev_app((sed_app)app);
        for (int on = 0; on < 4; on++) {
            int draws = dev.draws;
            dev_send((sed_event){.type = SED_EV_RADIO, .u.radio = {on & 1, on & 2}});
            dev_view(&v);
            TEST_ASSERT_EQUAL(on & 1, v.wifi);
            TEST_ASSERT_EQUAL(on >> 1, v.bluetooth);
            TEST_ASSERT_EQUAL(draws + (on > 0 || app > 0), dev.draws); // shown at once
        }
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_on_every_screen_except_main);
    RUN_TEST(test_minute_changes_during_the_stopwatch);
    RUN_TEST(test_unset_clock);
    RUN_TEST(test_battery);
    RUN_TEST(test_radio_symbols_only_while_on);
    return UNITY_END();
}
