#include "device.h"

void setUp(void) { dev_start(utc_ms(2027, 3, 3, 12, 0, 0)); }
void tearDown(void) {}

static void test_five_minutes(void)
{
    dev.s.device.update_interval = SED_UPDATE_5_MIN;
    dev_press(SET);
    int draws = dev.draws;
    dev_time(HOUR);
    TEST_ASSERT_EQUAL(draws + 12, dev.draws);
    CHECK_TEXT("as of 13:00", as_of);
}

static void test_by_hand(void)
{
    dev.s.device.update_interval = SED_UPDATE_MANUAL;
    dev_press(SET);
    int draws = dev.draws;
    TEST_ASSERT_EQUAL_INT64(SED_NEVER, dev.fx.next_wake);
    dev_time(DAY);
    TEST_ASSERT_EQUAL(draws, dev.draws);
    dev_press(SET);
    TEST_ASSERT_EQUAL(draws + 1, dev.draws);
}

static void test_alarm_rings_with_updates_by_hand(void)
{
    dev.s.device.update_interval = SED_UPDATE_MANUAL;
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 7, .repeat = SED_DAILY, .month_day = 1});
    TEST_ASSERT_EQUAL_INT64(utc_ms(2027, 3, 4, 7, 0, 0), dev.fx.next_wake);
    dev_until(utc_ms(2027, 3, 4, 7, 0, 0));
    TEST_ASSERT_EQUAL(1, dev.sounds);
}

static void test_bar_is_right_to_the_minute_with_any_interval(void)
{
    dev.s.device.update_interval = SED_UPDATE_MANUAL;
    dev_app(SED_APP_TIMERS);
    int draws = dev.draws;
    dev_time(MINUTE);
    TEST_ASSERT_EQUAL(draws + 1, dev.draws);
    CHECK_TEXT("12:01", time);
}

static void power_off(void)
{
    dev_app(SED_APP_MAIN);
    dev_hold(SET, 3000);
    dev_open_field("Power off");
}

static void test_power_off_needs_confirmation(void)
{
    power_off();
    CHECK_TEXT("Switch off?", title);
    CHECK_TEXT("Alarms will not ring while it is off.", message);
    dev_press(FUNCT);
    TEST_ASSERT_FALSE(dev.off);
    dev_press(SET);
    dev_press(SET);
    TEST_ASSERT_TRUE(dev.off);
}

static void test_power_off_cancels_timers(void)
{
    dev_app(SED_APP_TIMERS);
    dev_press(PLUS);
    power_off();
    CHECK_TEXT("Alarms will not ring while it is off.\nTimers will be cancelled.", message);
    dev_press(SET);
    dev_restart(false, HOUR);
    TEST_ASSERT_EQUAL(0, dev.sounds);
    TEST_ASSERT_EQUAL(SED_TIMER_READY, dev.s.timer[0].state);
}

static void test_retained_state_is_checked(void)
{
    TEST_ASSERT_TRUE(sed_state_valid(&dev.s));
    sed_state s;
    memset(&s, 0xA5, sizeof s);
    TEST_ASSERT_FALSE(sed_state_valid(&s));
    memset(&s, 0, sizeof s);
    TEST_ASSERT_FALSE(sed_state_valid(&s));
}

// Presses without sense, for a long time: nothing may break, and the device must always know when to wake.
static void test_random_use(void)
{
    uint32_t x = 12345;
    for (int i = 0; i < 60000; i++) {
        x = x * 1103515245 + 12345;
        uint32_t r = x >> 16;
        static const int holds[] = {50, 50, 50, 1200, 3100};
        if (dev.off) dev_restart(r & 1, MINUTE);
        sed_button b = (sed_button)(r % SED_BTN_COUNT);
        dev_hold(b, holds[r / 4 % 5]);
        if (r % 97 == 0) dev_time((int64_t)(r % 1000) * SECOND);
        sed_view v;
        dev_view(&v);
        TEST_ASSERT_TRUE(sed_state_valid(&dev.s));
        for (int k = 0; k < SED_RECORDS; k++) {
            uint8_t buf[SED_RECORD_MAX];
            sed_state copy = dev.s;
            size_t n = sed_record_write(&dev.s, (sed_record)k, buf);
            if (r % 16 == 0) TEST_ASSERT_TRUE(sed_record_read(&copy, (sed_record)k, buf, n));
        }
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_five_minutes);
    RUN_TEST(test_by_hand);
    RUN_TEST(test_alarm_rings_with_updates_by_hand);
    RUN_TEST(test_bar_is_right_to_the_minute_with_any_interval);
    RUN_TEST(test_power_off_needs_confirmation);
    RUN_TEST(test_power_off_cancels_timers);
    RUN_TEST(test_retained_state_is_checked);
    RUN_TEST(test_random_use);
    return UNITY_END();
}
