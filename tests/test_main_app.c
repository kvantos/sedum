#include "device.h"

void setUp(void)
{
    dev_start(utc_ms(2027, 1, 1, 13, 35, 20));
    dev_zone("Europe/Berlin", "Asia/Tokyo");
    dev_send((sed_event){.type = SED_EV_CLIMATE, .u.climate = {true, 2150, 45}});
    dev_send((sed_event){.type = SED_EV_BATTERY, .u.battery = {true, 85}});
}
void tearDown(void) {}

static void test_all_values(void)
{
    sed_view v;
    dev_view(&v);
    TEST_ASSERT_FALSE(v.has_bar);
    TEST_ASSERT_EQUAL_STRING("14:35", v.time);
    TEST_ASSERT_EQUAL_STRING("Fri 2027-01-01", v.date);
    TEST_ASSERT_EQUAL_STRING("Berlin", v.home);
    TEST_ASSERT_EQUAL_STRING("DST OFF", v.dst);
    TEST_ASSERT_EQUAL_STRING("Tokyo", v.second_name);
    TEST_ASSERT_EQUAL_STRING("22:35", v.second_time);
    TEST_ASSERT_EQUAL_STRING("21.5°C  45%", v.climate);
    TEST_ASSERT_EQUAL_STRING("No alarm set", v.alarm);
    TEST_ASSERT_EQUAL_STRING("", v.as_of);
    TEST_ASSERT_EQUAL(85, v.battery);
    TEST_ASSERT_FALSE(v.battery_low || v.mark_muted || v.mark_timer || v.mark_stopwatch || v.mark_missed);
}

static void test_other_day_in_the_second_zone(void)
{
    dev_until(utc_ms(2027, 1, 1, 15, 0, 0));
    CHECK_TEXT("00:00 +1", second_time);
    dev_zone("Asia/Tokyo", "America/New_York");
    CHECK_TEXT("10:00 -1", second_time);
}

static void test_daylight_saving(void)
{
    dev_until(utc_ms(2027, 3, 28, 0, 59, 0));
    CHECK_TEXT("DST OFF", dst);
    CHECK_TEXT("01:59", time);
    dev_time(MINUTE);
    CHECK_TEXT("DST ON", dst);
    CHECK_TEXT("03:00", time);
    dev_zone("Asia/Tokyo", "UTC"); // has none
    CHECK_TEXT("DST OFF", dst);
}

static void test_twelve_hours(void)
{
    dev.s.clock.hour12 = true;
    CHECK_TEXT("02:35", time);
    CHECK_TEXT("PM", am_pm);
    CHECK_TEXT("10:35 PM", second_time);
    dev_until(utc_ms(2027, 1, 1, 23, 5, 0));
    CHECK_TEXT("12:05", time);
    CHECK_TEXT("AM", am_pm);
}

static void test_temperature(void)
{
    dev_send((sed_event){.type = SED_EV_CLIMATE, .u.climate = {true, -45, 30}});
    CHECK_TEXT("-0.5°C  30%", climate);
    dev_send((sed_event){.type = SED_EV_CLIMATE, .u.climate = {true, -4, 30}});
    CHECK_TEXT("0.0°C  30%", climate);
    dev.s.clock.fahrenheit = true;
    dev_send((sed_event){.type = SED_EV_CLIMATE, .u.climate = {true, 2150, 30}});
    CHECK_TEXT("70.7°F  30%", climate);
    dev_send((sed_event){.type = SED_EV_CLIMATE, .u.climate = {false, 0, 0}});
    CHECK_TEXT("--°F  --%", climate);
}

static void test_date_formats(void)
{
    static const char *const texts[] = {"Fri 2027-01-01", "Fri 01.01.2027", "Fri 01/01/2027", "Fri 01/01/2027"};
    for (int f = 0; f < SED_DATE_FORMATS; f++) {
        dev.s.clock.date_format = (uint8_t)f;
        CHECK_TEXT(texts[f], date);
    }
    dev_time(DAY);
    CHECK_TEXT("Sat 01/02/2027", date);
}

static void test_unset_clock(void)
{
    dev_start_unset();
    sed_view v;
    dev_view(&v);
    TEST_ASSERT_TRUE(v.clock_unset);
    TEST_ASSERT_EQUAL_STRING("--:--", v.time);
    TEST_ASSERT_TRUE(strstr(v.message, "not set"));
    TEST_ASSERT_EQUAL_STRING("", v.alarm);
    TEST_ASSERT_EQUAL(-1, v.battery);
    dev_add_alarm((sed_alarm){.enabled = true, .repeat = SED_DAILY, .month_day = 1});
    CHECK_TEXT("Alarms are inactive", alarm);
}

static void test_wakes_at_each_minute(void)
{
    TEST_ASSERT_EQUAL_INT64(utc_ms(2027, 1, 1, 13, 36, 0), dev.fx.next_wake);
    TEST_ASSERT_EQUAL(SED_SLEEP_DEEP, dev.fx.sleep);
    int draws = dev.draws;
    dev_until(utc_ms(2027, 1, 1, 13, 36, 0));
    TEST_ASSERT_EQUAL(draws + 1, dev.draws);
    TEST_ASSERT_TRUE(dev.fx.measure_climate);
    TEST_ASSERT_TRUE(dev.fx.measure_battery);
    dev_time(DAY);
    TEST_ASSERT_EQUAL(draws + 1 + 1440, dev.draws);
    TEST_ASSERT_INT_WITHIN(2, 1440 / 30, dev.full_draws);
}

static void test_refresh(void)
{
    int full = dev.full_draws;
    dev_press(SET);
    TEST_ASSERT_EQUAL(full + 1, dev.full_draws);
    TEST_ASSERT_TRUE(dev.fx.measure_climate);
}

static void test_next_alarm(void)
{
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 7, .repeat = SED_DAILY, .month_day = 1});
    CHECK_TEXT("Alarm Sat 07:00", alarm);
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 15, .repeat = SED_ONCE, .month_day = 1});
    CHECK_TEXT("Alarm Fri 15:00", alarm);
    dev.s.alarm_count = 0;
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 7, .repeat = SED_MONTHLY, .month_day = 20});
    CHECK_TEXT("Alarm 01-20 07:00", alarm);
}

static void test_marks(void)
{
    dev.s.device.volume = 0;
    dev_send((sed_event){.type = SED_EV_BATTERY, .u.battery = {true, 15}});
    sed_view v;
    dev_view(&v);
    TEST_ASSERT_TRUE(v.mark_muted);
    TEST_ASSERT_TRUE(v.battery_low);
    dev_send((sed_event){.type = SED_EV_BATTERY, .u.battery = {true, 16}});
    dev_view(&v);
    TEST_ASSERT_FALSE(v.battery_low);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_all_values);
    RUN_TEST(test_other_day_in_the_second_zone);
    RUN_TEST(test_daylight_saving);
    RUN_TEST(test_twelve_hours);
    RUN_TEST(test_temperature);
    RUN_TEST(test_date_formats);
    RUN_TEST(test_unset_clock);
    RUN_TEST(test_wakes_at_each_minute);
    RUN_TEST(test_refresh);
    RUN_TEST(test_next_alarm);
    RUN_TEST(test_marks);
    return UNITY_END();
}
