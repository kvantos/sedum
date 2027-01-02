#include "scenes.h"

#include <stdio.h>

static void alarm(bool on, int hour, int minute, sed_repeat repeat, int days)
{
    dev_add_alarm((sed_alarm){.enabled = on,
                              .hour = (uint8_t)hour,
                              .minute = (uint8_t)minute,
                              .repeat = repeat,
                              .weekdays = (uint8_t)days,
                              .month_day = 31,
                              .year = 2027,
                              .month = 12,
                              .day = 31});
}

static void some_alarms(void)
{
    alarm(true, 7, 0, SED_WEEKDAYS, 0x1F);
    alarm(false, 9, 30, SED_WEEKDAYS, 0x60);
    alarm(true, 12, 0, SED_MONTHLY, 1);
    alarm(true, 22, 15, SED_DAILY, 1);
    alarm(false, 18, 45, SED_ON_DATE, 1);
    alarm(true, 6, 5, SED_WEEKDAYS, 0x15);
}

static void nothing(void) {}

static void main_busy(void)
{
    some_alarms();
    dev.s.device.volume = 0;
    dev.s.device.update_interval = SED_UPDATE_5_MIN;
    dev_send((sed_event){.type = SED_EV_BATTERY, .u.battery = {true, 9}});
    dev_send((sed_event){.type = SED_EV_RADIO, .u.radio = {true, true}});
    dev_app(SED_APP_TIMERS);
    dev_press(PLUS);
    dev_app(SED_APP_STOPWATCH);
    dev_press(PLUS);
    dev_app(SED_APP_MAIN);
    dev.s.alert[2].state = SED_ALERT_MISSED;
}

static void main_12h(void)
{
    dev_start(utc_ms(2027, 12, 29, 13, 0, 0));
    dev_send((sed_event){.type = SED_EV_CLIMATE, .u.climate = {true, 2150, 100}});
    dev_send((sed_event){.type = SED_EV_BATTERY, .u.battery = {true, 100}});
    dev.s.clock.hour12 = true;
    dev.s.clock.fahrenheit = true;
    dev.s.clock.date_format = SED_DATE_MDY_SLASH;
    alarm(true, 7, 0, SED_DAILY, 0);
    dev_zone("America/St_Johns", "America/North_Dakota/New_Salem");
}

static void main_long_names(void)
{
    dev.s.clock.hour12 = true;
    dev_zone("Europe/Busingen", "Asia/Kamchatka");
    alarm(true, 23, 59, SED_MONTHLY, 0);
    dev_send((sed_event){.type = SED_EV_CLIMATE, .u.climate = {false, 0, 0}});
}

static void face(int f)
{
    alarm(true, 7, 0, SED_DAILY, 0);
    dev.s.clock.face = (uint8_t)f;
}

static void face_12(void) { face(NUMBER_HANDS_12); }
static void face_24(void) { face(NUMBER_HANDS_24); }
static void face_one_12(void) { face(NUMBER_ONE_HAND_12); }
static void face_one_24(void) { face(NUMBER_ONE_HAND_24); }

static void face_busy(void)
{
    main_busy();
    dev.s.clock.hour12 = true;
    dev.s.clock.face = NUMBER_HANDS_12;
    dev.s.alert[1].state = SED_ALERT_SNOOZED;
    dev.s.alert[1].until = sed_steady(&dev.s, dev.now) + 9 * MINUTE;
}

static void face_info(void) { face(NUMBER_HANDS_12), dev_press(MINUS); }
static void face_busy_info(void) { face_busy(), dev_press(MINUS); }
static void main_info(void) { face(NUMBER_DIGITAL), dev_press(MINUS); }
static void main_turned(void) { main_busy(), dev.s.device.turned = 2; }
static void face_turned(void) { face(NUMBER_HANDS_24), dev.s.device.turned = 1; }
static void timers_turned(void) { dev.s.device.turned = 3, dev_app(SED_APP_TIMERS); }
static void face_no_alarm(void) { dev.s.clock.face = NUMBER_ONE_HAND_24; }

static void summer(void)
{
    dev_start(utc_ms(2027, 6, 30, 22, 30, 0)); // already July at home, still June in the second zone
    dev_zone("Europe/Berlin", "America/New_York");
    dev_send((sed_event){.type = SED_EV_CLIMATE, .u.climate = {true, 2780, 61}});
    dev_send((sed_event){.type = SED_EV_BATTERY, .u.battery = {true, 85}});
}

static void main_summer(void) { summer(); }
static void face_summer_info(void) { summer(), face(NUMBER_HANDS_12), dev_press(MINUS); }

static void calendar(void)
{
    dev_until(utc_ms(2027, 1, 12, 13, 0, 0));
    alarm(true, 7, 0, SED_WEEKDAYS, 0x04); // Wednesdays
    alarm(true, 9, 0, SED_MONTHLY, 0);     // the last day
    alarm(true, 18, 0, SED_DAILY, 0), dev.s.alarm[2].enabled = false;
    alarm(true, 20, 0, SED_ONCE, 0);
    dev_press(PLUS);
}

static void calendar_six_weeks(void)
{
    alarm(true, 7, 0, SED_WEEKDAYS, 0x1F);
    dev.s.clock.week_from_sunday = true;
    dev_press_n(PLUS, 5); // May 2027 starts on a Saturday
}

static void face_south(void)
{
    dev_start(utc_ms(2027, 1, 12, 8, 50, 0)); // the moon is growing
    dev_zone("Australia/Sydney", "Europe/Berlin");
    dev_send((sed_event){.type = SED_EV_CLIMATE, .u.climate = {true, -1240, 100}});
    dev.s.clock.face = NUMBER_HANDS_12;
}

static void main_unset(void) { dev_start_unset(); }

static void main_unset_with_alarm(void)
{
    dev_start_unset();
    alarm(true, 7, 0, SED_DAILY, 0);
}

static void main_snoozed(void)
{
    alarm(true, 14, 36, SED_DAILY, 0);
    dev_until(utc_ms(2027, 1, 1, 13, 36, 5));
    dev_press(PLUS);
}

static void alarms_empty(void) { dev_app(SED_APP_ALARMS); }

static void alarms_list(void)
{
    some_alarms();
    dev_app(SED_APP_ALARMS);
}

static void alarms_12h_bottom(void)
{
    some_alarms();
    dev.s.clock.hour12 = true;
    dev_app(SED_APP_ALARMS);
    dev_press(PLUS);
}

static void alarms_full(void)
{
    for (int i = 0; i < SED_MAX_ALARMS; i++) alarm(true, i + 8, 0, SED_DAILY, 0);
    dev_app(SED_APP_ALARMS);
    dev_press_n(MINUS, 7);
}

static void alarm_new(void)
{
    dev_app(SED_APP_ALARMS);
    dev_press(SET);
}

static void open_alarm(sed_repeat repeat, int days, int row)
{
    alarm(true, 7, 0, repeat, days);
    dev_app(SED_APP_ALARMS);
    dev_press(SET);
    for (int i = 0; i < row; i++) dev_press(MINUS);
}

static void alarm_list_weekdays(void) { open_alarm(SED_WEEKDAYS, 0x7F, 3); }
static void alarm_list_date(void) { open_alarm(SED_ON_DATE, 0, 0); }
static void alarm_days(void) { open_alarm(SED_WEEKDAYS, 0x7F, 3), dev_press(SET); }
static void alarm_date(void) { open_alarm(SED_ON_DATE, 0, 3), dev_press(SET); }
static void alarm_month_day(void) { open_alarm(SED_MONTHLY, 0, 3), dev_press(SET); }
static void alarm_on(void) { open_alarm(SED_DAILY, 0, 0), dev_press(SET); }
static void alarm_delete(void) { open_alarm(SED_DAILY, 0, 3), dev_press(SET); }

static void alarm_no_days(void)
{
    open_alarm(SED_WEEKDAYS, 1, 3);
    dev_press(SET);
    dev_press(PLUS);
    for (int i = 0; i < 7; i++) dev_press(SET);
}

static void alarm_past(void)
{
    open_alarm(SED_ON_DATE, 0, 3);
    dev_press(SET);
    dev_press_n(MINUS, 1);
    for (int i = 0; i < 3; i++) dev_press(SET);
}

static void timers_ready(void) { dev_app(SED_APP_TIMERS); }

static void timers_running(void)
{
    dev_app(SED_APP_TIMERS);
    dev_press(PLUS);
    dev_press(MINUS);
    dev_press(PLUS);
    dev_time(3 * SECOND);
    dev_press(PLUS);
    dev_press_n(MINUS, 2);
    dev_time(10 * SECOND);
}

static void timer_paused(void)
{
    dev_app(SED_APP_TIMERS);
    dev_press(PLUS);
    dev_time(3 * SECOND);
    dev_press(PLUS);
}

static void timer_length(void)
{
    dev_app(SED_APP_TIMERS);
    dev_press(SET);
    dev_press(SET);
}

static void stopwatch_zero(void) { dev_app(SED_APP_STOPWATCH); }

static void stopwatch_running(void)
{
    dev_app(SED_APP_STOPWATCH);
    dev_press(PLUS);
    for (int i = 0; i < 6; i++) {
        dev_time(61230 + i * 7310);
        dev_press(MINUS);
    }
    dev_time(4 * SECOND);
}

static void stopwatch_stopped(void)
{
    stopwatch_running();
    dev_press(PLUS);
}

static void stopwatch_hours(void)
{
    dev_app(SED_APP_STOPWATCH);
    dev_press(PLUS);
    for (int i = 0; i < 21; i++) {
        dev_time(35 * MINUTE + 12340);
        dev_press(MINUS);
    }
}

static void stopwatch_hours_stopped(void)
{
    stopwatch_hours();
    dev_press(PLUS);
}

static void alert_alarm(void)
{
    alarm(true, 14, 36, SED_DAILY, 0);
    dev_until(utc_ms(2027, 1, 1, 13, 36, 0));
}

static void alert_timer(void)
{
    dev_app(SED_APP_TIMERS);
    dev_press(PLUS);
    dev_time(MINUTE);
}

static void settings(int row, bool open)
{
    if (dev.s.nav.mode == SED_MODE_VIEW) dev_hold(SET, 3000);
    for (int i = 0; i < row; i++) dev_press(MINUS);
    if (open) dev_press(SET);
}

static void settings_top(void) { settings(0, false); }
static void settings_bottom(void) { settings(13, false); }
static void settings_long_names(void) { main_long_names(), settings(3, false); }
static void settings_unset(void) { dev_start_unset(), settings(0, false); }
static void edit_time(void) { settings(0, true), dev_press(SET); }
static void edit_time_12h(void) { dev.s.clock.hour12 = true, settings(0, true); }
static void edit_date(void) { settings(1, true); }
static void edit_date_numbers(void) { dev.s.clock.date_format = SED_DATE_YMD, settings(1, true); }
static void edit_face(void) { settings(9, true), dev_press(PLUS); }
static void edit_rotation(void) { settings(10, true), dev_press(PLUS); }
static void edit_region(void) { settings(2, true); }
static void edit_place(void) { settings(2, true), dev_press(SET); }
static void edit_hours(void) { settings(4, true); }
static void edit_degrees(void) { settings(5, true); }
static void edit_date_format(void) { settings(6, true); }
static void edit_week(void) { settings(7, true); }
static void edit_language(void) { settings(8, true); }
static void edit_muted(void) { settings(11, true), dev_hold(MINUS, 2000); }
static void edit_interval(void) { settings(12, true), dev_press(MINUS); }
static void power_off(void) { settings(13, true); }

static void power_off_with_timer(void)
{
    dev_app(SED_APP_TIMERS);
    dev_press(PLUS);
    dev_app(SED_APP_MAIN);
    power_off();
}

static void alarm_settings(void) { dev_app(SED_APP_ALARMS), settings(0, false); }
static void edit_snooze(void) { dev_app(SED_APP_ALARMS), settings(0, true); }
static void timer_settings(void) { dev_app(SED_APP_TIMERS), settings(0, false); }

#define S(f) {#f, f}
const scene scenes[] = {{"main", nothing},
                        S(main_busy),
                        S(main_12h),
                        S(main_long_names),
                        S(main_unset),
                        S(main_unset_with_alarm),
                        S(main_snoozed),
                        S(alarms_empty),
                        S(alarms_list),
                        S(alarms_12h_bottom),
                        S(alarms_full),
                        S(alarm_new),
                        S(alarm_list_weekdays),
                        S(alarm_list_date),
                        S(alarm_days),
                        S(alarm_date),
                        S(alarm_month_day),
                        S(alarm_on),
                        S(alarm_delete),
                        S(alarm_no_days),
                        S(alarm_past),
                        S(timers_ready),
                        S(timers_running),
                        S(timer_paused),
                        S(timer_length),
                        S(stopwatch_zero),
                        S(stopwatch_running),
                        S(stopwatch_stopped),
                        S(stopwatch_hours),
                        S(stopwatch_hours_stopped),
                        S(alert_alarm),
                        S(alert_timer),
                        S(face_12),
                        S(face_24),
                        S(face_one_12),
                        S(face_one_24),
                        S(face_busy),
                        S(face_info),
                        S(face_busy_info),
                        S(main_info),
                        S(main_turned),
                        S(main_summer),
                        S(face_summer_info),
                        S(face_no_alarm),
                        S(calendar),
                        S(calendar_six_weeks),
                        S(edit_rotation),
                        S(face_turned),
                        S(timers_turned),
                        S(face_south),
                        S(edit_face),
                        S(edit_date_numbers),
                        S(settings_top),
                        S(settings_bottom),
                        S(settings_long_names),
                        S(settings_unset),
                        S(edit_time),
                        S(edit_time_12h),
                        S(edit_date),
                        S(edit_region),
                        S(edit_place),
                        S(edit_hours),
                        S(edit_degrees),
                        S(edit_date_format),
                        S(edit_week),
                        S(edit_language),
                        S(edit_muted),
                        S(edit_interval),
                        S(power_off),
                        S(power_off_with_timer),
                        S(alarm_settings),
                        S(edit_snooze),
                        S(timer_settings)};
const int scene_count = sizeof scenes / sizeof scenes[0];

void scene_start(const scene *s, sed_language language)
{
    dev_start(utc_ms(2027, 1, 1, 13, 35, 20));
    dev_zone("Europe/Berlin", "Asia/Tokyo");
    dev_send((sed_event){.type = SED_EV_CLIMATE, .u.climate = {true, 2150, 45}});
    dev_send((sed_event){.type = SED_EV_BATTERY, .u.battery = {true, 85}});
    s->set_up();
    dev.s.clock.language = (uint8_t)language;
}
