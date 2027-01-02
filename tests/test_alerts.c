#include "device.h"

static const sed_alarm daily_13 = {.enabled = true, .hour = 13, .repeat = SED_DAILY, .month_day = 1};

void setUp(void)
{
    dev_start(utc_ms(2027, 3, 3, 12, 59, 0));
    dev_add_alarm(daily_13);
}
void tearDown(void) {}

static void test_stop(void)
{
    dev_time(MINUTE);
    TEST_ASSERT_EQUAL(SED_SOUND_ALARM, dev.sound);
    TEST_ASSERT_EQUAL(6, dev.fx.volume);
    TEST_ASSERT_EQUAL(SED_SLEEP_AWAKE, dev.fx.sleep);
    CHECK_TEXT("Alarm", title);
    CHECK_TEXT("13:00", big);
    dev_press(SET);
    TEST_ASSERT_EQUAL(SED_SOUND_STOP, dev.sound);
    dev_time(HOUR);
    TEST_ASSERT_EQUAL(1, dev.sounds);
}

static void snooze_with(sed_button b)
{
    setUp();
    dev_time(MINUTE + 5 * SECOND);
    dev_down(b);
    TEST_ASSERT_EQUAL(SED_SOUND_STOP, dev.sound);
    dev_up(b);
    CHECK_TEXT("Snoozed Wed 13:10", alarm); // also the next alarm on Main
    dev_time(10 * MINUTE - SECOND);
    TEST_ASSERT_EQUAL(1, dev.sounds);
    dev_time(SECOND);
    TEST_ASSERT_EQUAL(2, dev.sounds);
    TEST_ASSERT_EQUAL(SED_APP_MAIN, dev.s.nav.app); // FUNCT did not change the app
}

static void test_any_other_button_snoozes(void)
{
    snooze_with(FUNCT);
    snooze_with(PLUS);
    snooze_with(MINUS);
}

static void test_unanswered_alert_is_missed_after_three_snoozes(void)
{
    dev_time(MINUTE);
    for (int i = 1; i <= 4; i++) {
        TEST_ASSERT_EQUAL(i, dev.sounds);
        dev_time(59 * SECOND);
        TEST_ASSERT_EQUAL(SED_SOUND_ALARM, dev.sound);
        dev_time(SECOND);
        TEST_ASSERT_EQUAL(SED_SOUND_STOP, dev.sound);
        sed_view v;
        dev_view(&v);
        TEST_ASSERT_EQUAL(i == 4, v.mark_missed);
        dev_time(10 * MINUTE);
    }
    TEST_ASSERT_EQUAL(4, dev.sounds);
    dev_press(SET);
    sed_view v;
    dev_view(&v);
    TEST_ASSERT_FALSE(v.mark_missed);
}

static void test_answering_starts_the_count_again(void)
{
    dev_time(MINUTE);
    dev_time(MINUTE + 10 * MINUTE); // one by itself
    dev_press(PLUS);                // one by hand
    dev_time(11 * MINUTE);
    TEST_ASSERT_EQUAL(1, dev.s.alert[0].auto_snoozes + (dev.sound == SED_SOUND_ALARM ? 1 : 0));
    TEST_ASSERT_EQUAL(3, dev.sounds);
}

static void test_two_at_once_are_both_shown(void)
{
    dev_add_alarm(daily_13);
    dev_time(MINUTE);
    TEST_ASSERT_EQUAL(1, dev.sounds);
    dev_press(SET);
    TEST_ASSERT_EQUAL(2, dev.sounds);
    TEST_ASSERT_EQUAL(SED_SOUND_ALARM, dev.sound);
    dev_press(SET);
    TEST_ASSERT_EQUAL(SED_SOUND_STOP, dev.sound);
}

static void test_alert_during_editing_keeps_the_value(void)
{
    dev_hold(SET, 3100);
    dev_open_field("Volume");
    dev_press_n(PLUS, 2);
    dev_time(MINUTE);
    TEST_ASSERT_EQUAL(SED_SOUND_ALARM, dev.sound);
    dev_press(SET); // stops, and does not save
    TEST_ASSERT_EQUAL(SED_MODE_EDIT, dev.s.nav.mode);
    TEST_ASSERT_EQUAL(8, dev.s.nav.value[0]);
    TEST_ASSERT_EQUAL(6, dev.s.device.volume);
}

static void test_button_held_when_the_alert_starts(void)
{
    dev_time(59 * SECOND);
    dev_down(SET);
    dev_time(SECOND);
    TEST_ASSERT_EQUAL(SED_SOUND_ALARM, dev.sound);
    dev_time(3 * SECOND);
    dev_up(SET);
    TEST_ASSERT_EQUAL(SED_SOUND_ALARM, dev.sound); // that press was not meant for the alert
    TEST_ASSERT_EQUAL(SED_MODE_VIEW, dev.s.nav.mode);
}

static void test_late_event(void)
{
    dev.now += 90 * SECOND; // wakes half a minute late
    dev_send((sed_event){.type = SED_EV_TIME});
    TEST_ASSERT_EQUAL(SED_SOUND_ALARM, dev.sound);
    dev_time(59 * SECOND);
    TEST_ASSERT_EQUAL(SED_SOUND_ALARM, dev.sound); // a full minute all the same
}

static void test_alarm_missed_while_restarting(void)
{
    dev.stored_size[SED_REC_ALARMS] = sed_record_write(&dev.s, SED_REC_ALARMS, dev.stored[SED_REC_ALARMS]);
    dev_time(50 * SECOND);
    dev_restart(true, 15 * SECOND);
    TEST_ASSERT_EQUAL(SED_SOUND_ALARM, dev.sound);
}

static void test_alarm_passed_while_switched_off_is_silent(void)
{
    dev.stored_size[SED_REC_ALARMS] = sed_record_write(&dev.s, SED_REC_ALARMS, dev.stored[SED_REC_ALARMS]);
    dev_restart(false, 2 * HOUR);
    TEST_ASSERT_EQUAL(SED_SOUND_STOP, dev.sound);
    CHECK_TEXT("Alarm Thu 13:00", alarm);
}

static void test_snooze_survives_an_unexpected_restart(void)
{
    dev_time(MINUTE);
    dev_press(PLUS);
    TEST_ASSERT_TRUE(sed_state_valid(&dev.s)); // kept in the retained memory
    dev_send((sed_event){.type = SED_EV_START, .u.start = {true, true}});
    dev_time(10 * MINUTE);
    TEST_ASSERT_EQUAL(2, dev.sounds);
}

static void test_snooze_does_not_follow_the_clock(void)
{
    dev_time(MINUTE);
    dev_press(PLUS);
    dev_hold(SET, 3100);
    dev_open_field("Time");
    dev_press_n(PLUS, 5);
    dev_press(SET);
    dev_press(SET);
    dev_press(FUNCT);
    int64_t after = dev.s.alert[0].until + dev.s.correction - dev.now;
    TEST_ASSERT_INT64_WITHIN(10 * SECOND, 10 * MINUTE, after);
    dev_time(after);
    TEST_ASSERT_EQUAL(2, dev.sounds);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_stop);
    RUN_TEST(test_any_other_button_snoozes);
    RUN_TEST(test_unanswered_alert_is_missed_after_three_snoozes);
    RUN_TEST(test_answering_starts_the_count_again);
    RUN_TEST(test_two_at_once_are_both_shown);
    RUN_TEST(test_alert_during_editing_keeps_the_value);
    RUN_TEST(test_button_held_when_the_alert_starts);
    RUN_TEST(test_late_event);
    RUN_TEST(test_alarm_missed_while_restarting);
    RUN_TEST(test_alarm_passed_while_switched_off_is_silent);
    RUN_TEST(test_snooze_survives_an_unexpected_restart);
    RUN_TEST(test_snooze_does_not_follow_the_clock);
    return UNITY_END();
}
