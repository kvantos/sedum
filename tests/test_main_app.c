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
    TEST_ASSERT_EQUAL_STRING("Fri, January 1, 2027", v.date);
    TEST_ASSERT_EQUAL_STRING("Berlin", v.home);
    TEST_ASSERT_EQUAL_STRING("", v.dst);
    TEST_ASSERT_EQUAL_STRING("Tokyo", v.second_name);
    TEST_ASSERT_EQUAL_STRING("22:35", v.second_time);
    TEST_ASSERT_EQUAL_STRING("Jan 1", v.second_date);
    TEST_ASSERT_EQUAL_STRING("21.5°C", v.temperature);
    TEST_ASSERT_EQUAL_STRING("45%", v.humidity);
    TEST_ASSERT_EQUAL_STRING("No alarm set", v.alarm);
    TEST_ASSERT_EQUAL_STRING("", v.as_of);
    TEST_ASSERT_EQUAL(85, v.battery);
    TEST_ASSERT_FALSE(v.battery_low || v.mark_muted || v.mark_timer || v.mark_stopwatch || v.mark_missed);
}

static void test_other_day_in_the_second_zone(void)
{
    dev_until(utc_ms(2027, 1, 1, 15, 0, 0));
    CHECK_TEXT("00:00", second_time);
    CHECK_TEXT("Jan 2", second_date);
    CHECK_TEXT("January 2", dial_second_date);
    dev_zone("Asia/Tokyo", "America/New_York");
    CHECK_TEXT("10:00", second_time);
    CHECK_TEXT("Jan 1", second_date);
    CHECK_TEXT("Sat, January 2, 2027", date);
}

static void test_daylight_saving(void)
{
    dev_until(utc_ms(2027, 3, 28, 0, 59, 0));
    CHECK_TEXT("", dst);
    CHECK_TEXT("01:59", time);
    dev_time(MINUTE);
    CHECK_TEXT("DST", dst);
    CHECK_TEXT("03:00", time);
    dev_zone("Asia/Tokyo", "Europe/Berlin"); // Tokyo has none
    CHECK_TEXT("", dst);
    CHECK_TEXT("03:00 DST", second_time);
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
    CHECK_TEXT("-0.5°C", temperature);
    CHECK_TEXT("30%", humidity);
    dev_send((sed_event){.type = SED_EV_CLIMATE, .u.climate = {true, -4, 30}});
    CHECK_TEXT("0.0°C", temperature);
    CHECK_TEXT("30%", humidity);
    dev.s.clock.fahrenheit = true;
    dev_send((sed_event){.type = SED_EV_CLIMATE, .u.climate = {true, 2150, 30}});
    CHECK_TEXT("70.7°F", temperature);
    CHECK_TEXT("30%", humidity);
    dev_send((sed_event){.type = SED_EV_CLIMATE, .u.climate = {false, 0, 0}});
    CHECK_TEXT("--°F", temperature);
    CHECK_TEXT("--%", humidity);
}

static void test_date_formats(void)
{
    static const char *const texts[] = {"Fri, January 1, 2027", "Fri, 2027-01-01", "Fri, 01.01.2027", "Fri, 01/01/2027",
                                        "Fri, 01/01/2027"};
    for (int f = 0; f < SED_DATE_FORMATS; f++) {
        dev.s.clock.date_format = (uint8_t)f;
        CHECK_TEXT(texts[f], date);
    }
    dev_time(DAY);
    CHECK_TEXT("Sat, 01/02/2027", date);
    dev.s.clock.date_format = SED_DATE_NAME;
    dev.s.clock.language = SED_LANG_RU;
    CHECK_TEXT("Сб, 2 января 2027", date);
    dev_app(SED_APP_ALARMS);
    CHECK_TEXT("Сб, 2 янв", date);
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
    CHECK_TEXT("Alarm Jan 20 07:00", alarm);
}

// Compared with eclipses, which happen only at new moon (sun) and full moon (moon).
static void test_moon(void)
{
    const int64_t new_moons[] = {utc_ms(2024, 4, 8, 18, 21, 0),  utc_ms(2026, 8, 12, 17, 37, 0),
                                 utc_ms(2027, 2, 6, 15, 56, 0),  utc_ms(2027, 8, 2, 10, 5, 0),
                                 utc_ms(2028, 1, 26, 15, 12, 0), utc_ms(2028, 7, 22, 3, 2, 0)};
    const int64_t full_moons[] = {utc_ms(2025, 9, 7, 18, 9, 0), utc_ms(2026, 3, 3, 11, 38, 0),
                                  utc_ms(2028, 12, 31, 16, 48, 0)};
    for (size_t i = 0; i < 6; i++) {
        int a = sed_moon_angle(new_moons[i] / 1000);
        TEST_ASSERT_INT_WITHIN(9, 0, a > 180 ? a - 360 : a); // 9 degrees are 18 hours
    }
    for (size_t i = 0; i < 3; i++) TEST_ASSERT_INT_WITHIN(9, 180, sed_moon_angle(full_moons[i] / 1000));
    TEST_ASSERT_INT_WITHIN(1, 90, sed_moon_angle(947168374 + 637861));
    sed_view v;
    dev_view(&v);
    TEST_ASSERT_FALSE(v.moon_south);
    dev_zone("Australia/Sydney", "UTC");
    dev_view(&v);
    TEST_ASSERT_TRUE(v.moon_south);
    dev_start_unset();
    dev_view(&v);
    TEST_ASSERT_EQUAL(-1, v.moon);
}

static void test_moon_day(void)
{
    const int64_t new_moon = 947168374;
    TEST_ASSERT_EQUAL(1, sed_moon_day(new_moon));
    TEST_ASSERT_EQUAL(1, sed_moon_day(new_moon + 86399));
    TEST_ASSERT_EQUAL(2, sed_moon_day(new_moon + 86400));
    TEST_ASSERT_EQUAL(30, sed_moon_day(new_moon + 29 * 86400));
    TEST_ASSERT_EQUAL(1, sed_moon_day(new_moon + 30 * 86400)); // a month has 29.5 days
    TEST_ASSERT_EQUAL(30, sed_moon_day(new_moon - 1));
}

// The whole degrees of what the digital face shows: 21.99 is 22.0 there.
static void test_cold_on_a_face_with_hands(void)
{
    static const struct {
        int centi;
        const char *text;
    } t[] = {{-1240, "-12C/45%"}, {-40, "0C/45%"}, {2194, "21C/45%"}, {2199, "22C/45%"}};
    for (size_t i = 0; i < 4; i++) {
        dev_send((sed_event){.type = SED_EV_CLIMATE, .u.climate = {true, (int16_t)t[i].centi, 45}});
        CHECK_TEXT(t[i].text, dial_climate);
    }
    dev_send((sed_event){.type = SED_EV_CLIMATE, .u.climate = {false, 0, 0}});
    CHECK_TEXT("--C/--%", dial_climate);
}

static void test_face_with_hands(void)
{
    dev.s.clock.face = NUMBER_HANDS_24;
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 7, .repeat = SED_DAILY, .month_day = 1});
    sed_view v;
    dev_view(&v);
    TEST_ASSERT_EQUAL(NUMBER_HANDS_24, v.face);
    TEST_ASSERT_EQUAL(14 * 60 + 35, v.minutes);
    TEST_ASSERT_EQUAL(22 * 60 + 35, v.second_minutes);
    TEST_ASSERT_EQUAL_STRING("Fri", v.dial_weekday);
    TEST_ASSERT_EQUAL_STRING("January 1", v.dial_date);
    TEST_ASSERT_EQUAL_STRING("1", v.dial_day);
    TEST_ASSERT_EQUAL_STRING("21C/45%", v.dial_climate); // only what stands before the dot
    TEST_ASSERT_EQUAL_STRING("Sat", v.alarm_day);
    TEST_ASSERT_EQUAL_STRING("07:00", v.alarm_time);
    dev_start_unset();
    dev.s.clock.face = NUMBER_HANDS_24;
    dev_view(&v);
    TEST_ASSERT_EQUAL(NUMBER_DIGITAL, v.face); // hands cannot show an unknown time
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
    RUN_TEST(test_moon);
    RUN_TEST(test_moon_day);
    RUN_TEST(test_cold_on_a_face_with_hands);
    RUN_TEST(test_face_with_hands);
    RUN_TEST(test_marks);
    return UNITY_END();
}
