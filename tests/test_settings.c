#include "device.h"

void setUp(void) { dev_start(utc_ms(2027, 3, 3, 12, 0, 0)); }
void tearDown(void) {}

static void open_settings(void)
{
    if (dev.s.nav.mode == SED_MODE_VIEW) dev_hold(SET, 3000);
}

// US2: everything from an unset device, with four buttons only.
static void test_first_setup(void)
{
    dev_start_unset();
    open_settings();
    dev_open_field("Time"); // starts at 12:00
    CHECK_TEXT("12:00", value);
    dev_press_n(PLUS, 2);
    dev_press(SET);
    dev_press_n(MINUS, 1); // 14:59
    dev_press(SET);
    TEST_ASSERT_FALSE(dev.s.clock_known); // the date comes next, by itself
    CHECK_TEXT("Jan 1, 2027", value);
    dev_press_n(PLUS, 2);
    dev_press(SET);
    dev_press_n(MINUS, 1);
    dev_press(SET);
    CHECK_TEXT("Mar 31, 2027", value);
    CHECK_TEXT("Wed", message);
    dev_press(SET);
    TEST_ASSERT_TRUE(dev.s.clock_known);
    TEST_ASSERT_EQUAL_STRING("14:59", dev_row("Time"));
    TEST_ASSERT_EQUAL_STRING("Mar 31, 2027", dev_row("Date"));
    dev_press(FUNCT);
    CHECK_TEXT("14:59", time);
    dev_time(MINUTE); // the time it took to choose the date is counted
    CHECK_TEXT("15:00", time);
}

static void test_unset_clock_asks_the_time_before_the_date(void)
{
    dev_start_unset();
    open_settings();
    dev_open_field("Date");
    CHECK_TEXT("Time", title);
}

static void test_back_drops_the_change(void)
{
    open_settings();
    dev_open_field("Volume");
    dev_press_n(PLUS, 3);
    CHECK_TEXT("9", value);
    dev_press(FUNCT);
    TEST_ASSERT_EQUAL(6, dev.s.device.volume);
    TEST_ASSERT_EQUAL_STRING("6", dev_row("Volume"));
    TEST_ASSERT_EQUAL(0, dev.saved);
}

static void test_ok_saves_and_selects_the_next_field(void)
{
    open_settings();
    dev_open_field("Hours");
    dev_press(PLUS);
    dev_press(SET);
    TEST_ASSERT_TRUE(dev.s.clock.hour12);
    TEST_ASSERT_EQUAL(1 << SED_REC_CLOCK, dev.saved);
    sed_view v;
    dev_view(&v);
    TEST_ASSERT_EQUAL_STRING("Degrees", v.row[v.selected].left);
}

static void test_edit_is_dropped_after_two_minutes(void)
{
    open_settings();
    dev_open_field("Volume");
    dev_press(PLUS);
    dev_time(2 * MINUTE);
    TEST_ASSERT_EQUAL(SED_MODE_VIEW, dev.s.nav.mode);
    TEST_ASSERT_EQUAL(6, dev.s.device.volume);
}

static void test_volume_stops_at_its_limits(void)
{
    open_settings();
    dev_open_field("Volume");
    dev_press_n(PLUS, 9);
    CHECK_TEXT("10", value);
    dev_hold(MINUS, 5000);
    CHECK_TEXT("Muted", value);
}

static void test_zone_by_region_and_place(void)
{
    open_settings();
    dev_open_field("Home");
    CHECK_TEXT("UTC", value);
    for (int i = 0; i < 20; i++) {
        sed_view v;
        dev_view(&v);
        if (strcmp(v.value, "Europe") == 0) break;
        dev_press(PLUS);
    }
    CHECK_TEXT("Europe", value);
    dev_press(SET);
    CHECK_TEXT("Amsterdam", value);
    CHECK_TEXT("UTC+01:00   13:00", message);
    dev_press_n(PLUS, 5);
    CHECK_TEXT("Berlin", value);
    dev_press(SET);
    TEST_ASSERT_EQUAL_STRING("Europe/Berlin", sed_zones[dev.s.clock.home_zone].name);
    TEST_ASSERT_EQUAL_STRING("Berlin", dev_row("Home"));
    dev_open_field("Home"); // opens at the chosen place
    dev_press(SET);
    CHECK_TEXT("Berlin", value);
}

static void test_every_zone_can_be_chosen(void)
{
    for (int l = 0; l < SED_LANGS; l++) {
        dev.s.clock.language = (uint8_t)l;
        for (uint16_t z = 0; z < sed_zone_count; z++) {
            dev.s.clock.home_zone = z;
            dev.s.nav.mode = SED_MODE_LIST;
            dev.s.nav.edit_from = SED_MODE_LIST;
            dev.s.nav.row = 2;
            dev_press(SET);
            for (int i = 0; i < 2 && dev.s.nav.mode == SED_MODE_EDIT; i++) dev_press(SET);
            TEST_ASSERT_EQUAL(z, dev.s.clock.home_zone);
        }
    }
}

static void test_last_day_follows_the_month(void)
{
    open_settings();
    dev.s.clock.date_format = SED_DATE_YMD;
    dev_open_field("Date"); // 2027-03-03
    dev_press(SET);
    dev_press(SET);
    dev_press_n(MINUS, 3); // wraps to 31
    CHECK_TEXT("2027-03-31", value);
    dev_press(FUNCT);
    dev.s.clock.date_format = SED_DATE_DMY_DOT; // now the day is first
    dev_open_field("Date");
    dev_press_n(MINUS, 3);
    dev_press(SET);
    dev_press(MINUS);
    CHECK_TEXT("28.02.2027", value);
}

static void test_settings_are_kept(void)
{
    open_settings();
    dev_open_field("2nd zone");
    dev_press(MINUS); // Pacific
    dev_press(SET);
    dev_press(SET);
    dev_open_field("Degrees");
    dev_press(PLUS);
    dev_press(SET);
    dev_open_field("Date as");
    dev_press_n(PLUS, 1);
    dev_press(SET);
    dev_open_field("Week from");
    dev_press_n(PLUS, 1);
    dev_press(SET);
    dev_open_field("Update");
    dev_press_n(PLUS, 1);
    dev_press(SET);
    sed_clock_settings clock = dev.s.clock;
    sed_device_settings kept = dev.s.device;
    dev_restart(false, HOUR);
    TEST_ASSERT_EQUAL_MEMORY(&clock, &dev.s.clock, sizeof clock);
    TEST_ASSERT_EQUAL_MEMORY(&kept, &dev.s.device, sizeof kept);
    TEST_ASSERT_TRUE(dev.s.clock.fahrenheit && dev.s.clock.week_from_sunday);
}

static void test_date_with_month_name_follows_the_language(void)
{
    dev.s.clock.language = SED_LANG_DE;
    dev.s.nav.mode = SED_MODE_LIST;
    dev.s.nav.edit_from = SED_MODE_LIST;
    dev.s.nav.row = 1;
    dev_press(SET);
    sed_view v;
    dev_view(&v);
    TEST_ASSERT_EQUAL_STRING("3. März 2027", v.value);
    TEST_ASSERT_EQUAL(0, v.mark_from); // the day comes first
    TEST_ASSERT_EQUAL(1, v.mark_length);
    dev_press(SET);
    dev_press(PLUS);
    dev_view(&v);
    TEST_ASSERT_EQUAL_STRING("3. Apr 2027", v.value);
    TEST_ASSERT_EQUAL(3, v.mark_from);
    TEST_ASSERT_EQUAL(3, v.mark_length);
}

static void test_clock_face(void)
{
    open_settings();
    dev_open_field("Clock face");
    CHECK_TEXT("Digital", value);
    dev_press_n(PLUS, 4);
    CHECK_TEXT("One hand, 24 h", value);
    dev_press(SET);
    dev_restart(false, HOUR);
    TEST_ASSERT_EQUAL(NUMBER_ONE_HAND_24, dev.s.clock.face);
}

static void test_language(void)
{
    open_settings();
    dev_open_field("Language");
    CHECK_TEXT("English", value);
    dev_press(PLUS);
    CHECK_TEXT("Русский", value);
    dev_press(SET);
    TEST_ASSERT_EQUAL(SED_LANG_RU, dev.s.clock.language);
}

static void test_setting_time_keeps_date_and_starts_at_zero_seconds(void)
{
    dev_time(25 * SECOND);
    open_settings();
    dev_open_field("Time");
    dev_press(SET);
    dev_press_n(PLUS, 5);
    dev_down(SET);
    TEST_ASSERT_EQUAL_INT64(utc_ms(2027, 3, 3, 12, 5, 0), dev.now);
}

// ---- alarm editing ----

static void test_add_an_alarm(void)
{
    dev_app(SED_APP_ALARMS);
    CHECK_TEXT("+ Add the first alarm", row[0].left);
    dev_press(SET);
    CHECK_TEXT("07:00", value);
    dev_press(FUNCT); // changed my mind
    TEST_ASSERT_EQUAL(0, dev.s.alarm_count);
    dev_press(SET);
    dev_press(MINUS);
    dev_press(SET);
    dev_press_n(PLUS, 30);
    dev_press(SET);
    TEST_ASSERT_EQUAL(1, dev.s.alarm_count);
    TEST_ASSERT_TRUE(dev.s.alarm[0].enabled);
    dev_open_field("Repeat");
    dev_press_n(PLUS, 2);
    CHECK_TEXT("Weekdays", value);
    dev_press(SET);
    CHECK_TEXT("Mon Yes", value); // the days follow by themselves
    dev_press(PLUS);
    for (int i = 0; i < 7; i++) dev_press(SET);
    TEST_ASSERT_EQUAL_STRING("Tue Wed Thu Fri", dev_row("Days"));
    dev_press(FUNCT);
    CHECK_TEXT("06:30", row[0].left);
    CHECK_TEXT("4 days", row[0].right);
    CHECK_TEXT("+ Add alarm", row[1].left);
}

static void test_every_switched_off_alarm_says_so(void)
{
    for (int r = 0; r < SED_REPEATS; r++)
        dev_add_alarm((sed_alarm){.enabled = false,
                                  .hour = 7,
                                  .repeat = (uint8_t)r,
                                  .weekdays = 1,
                                  .month_day = 1,
                                  .year = 2028,
                                  .month = 1,
                                  .day = 1});
    dev_app(SED_APP_ALARMS);
    sed_view v;
    dev_view(&v);
    for (int r = 0; r < SED_REPEATS; r++) TEST_ASSERT_EQUAL_STRING_LEN("(Off) ", v.row[r].right, 6);
}

static void test_no_days_chosen(void)
{
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 7, .repeat = SED_WEEKDAYS, .weekdays = 1, .month_day = 1});
    dev_app(SED_APP_ALARMS);
    dev_press(SET);
    dev_open_field("Days");
    dev_press(PLUS);
    for (int i = 0; i < 7; i++) dev_press(SET);
    CHECK_TEXT("Choose at least one day", message);
    TEST_ASSERT_EQUAL(1, dev.s.alarm[0].weekdays);
}

static void test_past_date_is_refused(void)
{
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 7, .repeat = SED_ONCE, .month_day = 1});
    dev_app(SED_APP_ALARMS);
    dev_press(SET);
    dev_open_field("Repeat");
    dev_press_n(PLUS, 3);
    dev_press(SET);
    CHECK_TEXT("Mar 4, 2027", value); // the first day on which 07:00 is still to come
    dev_press(SET);
    dev_press(MINUS);
    dev_press(SET);
    dev_press(SET);
    CHECK_TEXT("This moment has passed", message);
    TEST_ASSERT_EQUAL(SED_MODE_EDIT, dev.s.nav.mode);
    TEST_ASSERT_EQUAL(4, dev.s.alarm[0].day);
}

static void test_delete_needs_confirmation(void)
{
    for (int i = 0; i < 3; i++)
        dev_add_alarm((sed_alarm){.enabled = true, .hour = (uint8_t)(1 + i), .repeat = SED_DAILY, .month_day = 1});
    dev_app(SED_APP_ALARMS);
    dev_press(MINUS);
    dev_press(SET);
    dev_open_field("Delete");
    CHECK_TEXT("Delete this alarm?", title);
    CHECK_TEXT("02:00", message);
    dev_press(FUNCT); // NO
    TEST_ASSERT_EQUAL(3, dev.s.alarm_count);
    dev_press(SET);
    dev_press(SET); // YES
    TEST_ASSERT_EQUAL(2, dev.s.alarm_count);
    TEST_ASSERT_EQUAL(1, dev.s.alarm[0].hour);
    TEST_ASSERT_EQUAL(3, dev.s.alarm[1].hour);
}

static void test_ten_alarms_at_most(void)
{
    for (int i = 0; i < SED_MAX_ALARMS; i++)
        dev_add_alarm((sed_alarm){.enabled = true, .hour = (uint8_t)i, .repeat = SED_DAILY, .month_day = 1});
    dev_app(SED_APP_ALARMS);
    CHECK_TEXT("Alarms: list is full", title);
    dev_press(PLUS); // wraps to the last one, and there is no row for adding
    TEST_ASSERT_EQUAL(9, dev.s.nav.alarm_row);
    dev_press(SET);
    TEST_ASSERT_EQUAL(9, dev.s.nav.draft.hour);
}

static void test_monthly_note_for_short_months(void)
{
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 7, .repeat = SED_MONTHLY, .month_day = 28});
    dev_app(SED_APP_ALARMS);
    dev_press(SET);
    dev_open_field("Day");
    CHECK_TEXT("", message);
    dev_press(PLUS);
    CHECK_TEXT("In shorter months: on the last day", message);
}

static void test_date_alarm_on_an_unset_clock_can_be_stored(void)
{
    dev_start_unset();
    dev_add_alarm((sed_alarm){.enabled = true, .hour = 7, .repeat = SED_ONCE, .month_day = 1});
    dev_app(SED_APP_ALARMS);
    dev_press(SET);
    dev_open_field("Repeat");
    dev_press_n(PLUS, 3);
    dev_press(SET);
    dev_restart(false, 0);
    TEST_ASSERT_EQUAL(2027, dev.s.alarm[0].year);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_first_setup);
    RUN_TEST(test_unset_clock_asks_the_time_before_the_date);
    RUN_TEST(test_back_drops_the_change);
    RUN_TEST(test_ok_saves_and_selects_the_next_field);
    RUN_TEST(test_edit_is_dropped_after_two_minutes);
    RUN_TEST(test_volume_stops_at_its_limits);
    RUN_TEST(test_zone_by_region_and_place);
    RUN_TEST(test_every_zone_can_be_chosen);
    RUN_TEST(test_last_day_follows_the_month);
    RUN_TEST(test_settings_are_kept);
    RUN_TEST(test_date_with_month_name_follows_the_language);
    RUN_TEST(test_clock_face);
    RUN_TEST(test_language);
    RUN_TEST(test_setting_time_keeps_date_and_starts_at_zero_seconds);
    RUN_TEST(test_add_an_alarm);
    RUN_TEST(test_every_switched_off_alarm_says_so);
    RUN_TEST(test_no_days_chosen);
    RUN_TEST(test_past_date_is_refused);
    RUN_TEST(test_delete_needs_confirmation);
    RUN_TEST(test_ten_alarms_at_most);
    RUN_TEST(test_monthly_note_for_short_months);
    RUN_TEST(test_date_alarm_on_an_unset_clock_can_be_stored);
    return UNITY_END();
}
