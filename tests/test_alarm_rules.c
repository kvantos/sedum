#include "device.h"

// 2027-03-03 is a Wednesday.
void setUp(void)
{
    dev_start(utc_ms(2027, 3, 3, 12, 0, 0));
    dev_zone("Europe/Berlin", "Asia/Tokyo");
}
void tearDown(void) {}

static void rings_at(int64_t expected)
{
    int before = dev.sounds;
    dev_until(expected - 1);
    TEST_ASSERT_EQUAL_MESSAGE(before, dev.sounds, "rang too early");
    dev_until(expected);
    TEST_ASSERT_EQUAL_MESSAGE(before + 1, dev.sounds, "did not ring");
    dev_press(SET);
    TEST_ASSERT_EQUAL(SED_SOUND_STOP, dev.sound);
}

static void silent_until(int64_t t)
{
    int before = dev.sounds;
    dev_until(t);
    TEST_ASSERT_EQUAL(before, dev.sounds);
}

static void test_once(void)
{
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 7, .repeat = SED_ONCE, .month_day = 1});
    rings_at(utc_ms(2027, 3, 4, 6, 0, 0)); // 07:00 in Berlin, tomorrow
    TEST_ASSERT_FALSE(dev.s.alarm[0].enabled);
    TEST_ASSERT_EQUAL(1, dev.s.alarm_count); // stays in the list
    silent_until(utc_ms(2027, 3, 8, 0, 0, 0));
}

static void test_daily(void)
{
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 14, .minute = 30, .repeat = SED_DAILY, .month_day = 1});
    for (int d = 3; d < 20; d++) rings_at(utc_ms(2027, 3, d, 13, 30, 0));
}

static void test_weekdays(void)
{
    dev_add_alarm(
        (sed_alarm){.enabled = true, .hour = 8, .repeat = SED_WEEKDAYS, .weekdays = 1 << 0 | 1 << 6, .month_day = 1});
    rings_at(utc_ms(2027, 3, 7, 7, 0, 0)); // Sunday
    rings_at(utc_ms(2027, 3, 8, 7, 0, 0)); // Monday
    rings_at(utc_ms(2027, 3, 14, 7, 0, 0));
}

static void test_on_date(void)
{
    dev_add_alarm((sed_alarm){
        .enabled = true, .hour = 0, .repeat = SED_ON_DATE, .year = 2028, .month = 2, .day = 29, .month_day = 1});
    rings_at(utc_ms(2028, 2, 28, 23, 0, 0));
    TEST_ASSERT_FALSE(dev.s.alarm[0].enabled);
}

static void test_monthly_on_31(void)
{
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 12, .repeat = SED_MONTHLY, .month_day = 31});
    rings_at(utc_ms(2027, 3, 31, 10, 0, 0));
    rings_at(utc_ms(2027, 4, 30, 10, 0, 0));
    rings_at(utc_ms(2027, 5, 31, 10, 0, 0));
}

static void test_monthly_in_february(void)
{
    dev_start(utc_ms(2028, 2, 1, 12, 0, 0));
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 12, .repeat = SED_MONTHLY, .month_day = 30});
    rings_at(utc_ms(2028, 2, 29, 12, 0, 0));
    rings_at(utc_ms(2028, 3, 30, 12, 0, 0));
}

static void test_skipped_hour(void)
{
    dev_start(utc_ms(2027, 3, 27, 12, 0, 0));
    dev_zone("Europe/Berlin", "UTC");
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 2, .minute = 30, .repeat = SED_DAILY, .month_day = 1});
    rings_at(utc_ms(2027, 3, 28, 1, 0, 0)); // 02:30 does not exist: rings when the clock jumps
    rings_at(utc_ms(2027, 3, 29, 0, 30, 0));
}

static void test_repeated_hour_rings_once(void)
{
    dev_start(utc_ms(2027, 10, 30, 12, 0, 0));
    dev_zone("Europe/Berlin", "UTC");
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 2, .minute = 30, .repeat = SED_DAILY, .month_day = 1});
    rings_at(utc_ms(2027, 10, 31, 0, 30, 0));
    rings_at(utc_ms(2027, 11, 1, 1, 30, 0));
}

static void set_hour(int ups)
{
    dev_hold(SET, 3100);
    dev_open_field("Time");
    if (ups > 0) dev_press_n(PLUS, ups);
    else dev_press_n(MINUS, -ups);
    dev_press(SET);
    dev_press(SET);
    dev_hold(FUNCT, 100);
}

static void test_clock_moved_over_an_alarm(void)
{
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 14, .repeat = SED_DAILY, .month_day = 1}); // it is 13:00
    set_hour(2);
    TEST_ASSERT_EQUAL(0, dev.sounds); // passed silently
    silent_until(utc_ms(2027, 3, 4, 12, 59, 59));
    rings_at(utc_ms(2027, 3, 4, 13, 0, 0));
}

static void test_clock_moved_back_before_an_alarm(void)
{
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 14, .repeat = SED_DAILY, .month_day = 1});
    rings_at(utc_ms(2027, 3, 3, 13, 0, 0));
    set_hour(-1);
    rings_at(utc_ms(2027, 3, 3, 13, 0, 0)); // the new clock reaches 14:00 again
}

static void test_new_home_zone(void)
{
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 7, .repeat = SED_DAILY, .month_day = 1});
    dev_zone("America/New_York", "UTC");
    dev_send((sed_event){.type = SED_EV_TIME});
    rings_at(utc_ms(2027, 3, 4, 12, 0, 0));
}

static void test_off_alarm_is_silent(void)
{
    dev_add_alarm((sed_alarm){.enabled = false, .hour = 14, .repeat = SED_DAILY, .month_day = 1});
    silent_until(utc_ms(2027, 3, 6, 0, 0, 0));
}

static void test_unset_clock_rings_nothing(void)
{
    dev_start_unset();
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 0, .minute = 5, .repeat = SED_DAILY, .month_day = 1});
    silent_until(dev.now + 2 * DAY);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_once);
    RUN_TEST(test_daily);
    RUN_TEST(test_weekdays);
    RUN_TEST(test_on_date);
    RUN_TEST(test_monthly_on_31);
    RUN_TEST(test_monthly_in_february);
    RUN_TEST(test_skipped_hour);
    RUN_TEST(test_repeated_hour_rings_once);
    RUN_TEST(test_clock_moved_over_an_alarm);
    RUN_TEST(test_clock_moved_back_before_an_alarm);
    RUN_TEST(test_new_home_zone);
    RUN_TEST(test_off_alarm_is_silent);
    RUN_TEST(test_unset_clock_rings_nothing);
    return UNITY_END();
}
