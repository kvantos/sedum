// US6: a button has a label exactly when it does something, on every screen and in every state.
#include <stdio.h>

#include "scenes.h"

void setUp(void) {}
void tearDown(void) {}

// Whether holding or pressing b changes anything that matters.
static bool does_something(const scene *s, sed_button b, int ms)
{
    scene_start(s, SED_LANG_EN);
    sed_state before = dev.s;
    dev_down(b);
    dev_time(ms);
    dev_up(b);
    bool refreshed = dev.s.nav.app == SED_APP_MAIN && dev.fx.redraw == SED_REDRAW_FULL;
    for (int i = 0; i < SED_ALERTS; i++) // any press clears "missed"
        if (before.alert[i].state == SED_ALERT_MISSED) before.alert[i].state = SED_ALERT_NONE;
    return refreshed || before.nav.app != dev.s.nav.app || before.nav.mode != dev.s.nav.mode ||
           before.nav.row != dev.s.nav.row || before.nav.part != dev.s.nav.part ||
           before.nav.field != dev.s.nav.field || before.ringing != dev.s.ringing ||
           before.nav.alarm_row != dev.s.nav.alarm_row || before.nav.timer != dev.s.nav.timer ||
           memcmp(before.nav.value, dev.s.nav.value, sizeof before.nav.value) != 0 ||
           before.nav.message != dev.s.nav.message || memcmp(before.timer, dev.s.timer, sizeof before.timer) != 0 ||
           memcmp(&before.stopwatch, &dev.s.stopwatch, sizeof before.stopwatch) != 0 ||
           before.nav.look != dev.s.nav.look || before.nav.month != dev.s.nav.month ||
           before.device.turned != dev.s.device.turned || memcmp(before.alarm, dev.s.alarm, sizeof before.alarm) != 0 ||
           dev.off || memcmp(&before.clock, &dev.s.clock, sizeof before.clock) != 0;
}

static void test_label_exactly_when_there_is_a_job(void)
{
    int wrong = 0;
    for (int i = 0; i < scene_count; i++) {
        for (int b = 0; b < SED_BTN_COUNT; b++) {
            sed_view v;
            scene_start(&scenes[i], SED_LANG_EN);
            dev_view(&v);
            if (dev.s.stopwatch.laps_full && b == MINUS) continue; // LAP only says that the list is full
            if (!v.has_bar && b == SET) continue; // REFRESH has no label: see test_refresh_without_a_label
            bool press = does_something(&scenes[i], (sed_button)b, 50);
            // Without a hold job, holding is a press, or several that may cancel each other.
            bool hold = press;
            if (v.label[b].hold[0] || !press) hold = does_something(&scenes[i], (sed_button)b, b == SET ? 3050 : 1050);
            bool expected_hold = v.label[b].hold[0] || v.label[b].press[0];
            if (press != (v.label[b].press[0] != 0) || hold != expected_hold) {
                printf("%s, button %d: label '%s' hold '%s', but press does %d and hold does %d\n", scenes[i].name, b,
                       v.label[b].press, v.label[b].hold, press, hold);
                wrong++;
            }
        }
    }
    TEST_ASSERT_EQUAL(0, wrong);
}

// In a list SET opens a value to change it, and in the open value SET sets it.
static void test_refresh_without_a_label(void)
{
    dev_start(utc_ms(2027, 1, 1, 12, 0, 0));
    CHECK_TEXT("", label[SET].press);
    CHECK_TEXT("SETUP", label[SET].hold);
    int full = dev.full_draws;
    dev_press(SET);
    TEST_ASSERT_EQUAL(full + 1, dev.full_draws);
}

static void test_words_for_changing_a_value(void)
{
    dev_start(utc_ms(2027, 1, 1, 12, 0, 0));
    dev_hold(SET, 3100);
    CHECK_TEXT("EDIT", label[SET].press);
    dev_press(SET);
    CHECK_TEXT("SET", label[SET].press);
    dev_press_n(FUNCT, 1);
    dev_press(MINUS);
    CHECK_TEXT("EDIT", label[SET].press);
    dev_press(PLUS);
    dev_press(PLUS); // the last row: power off is not a value
    CHECK_TEXT("OK", label[SET].press);
}

static void test_words_change_with_the_state(void)
{
    dev_start(utc_ms(2027, 1, 1, 12, 0, 0));
    dev_app(SED_APP_STOPWATCH);
    CHECK_TEXT("START", label[PLUS].press);
    CHECK_TEXT("", label[MINUS].press);
    dev_press(PLUS);
    CHECK_TEXT("STOP", label[PLUS].press);
    CHECK_TEXT("LAP", label[MINUS].press);
    dev_press(PLUS);
    CHECK_TEXT("RESET", label[MINUS].hold);
    CHECK_TEXT("HOME", label[FUNCT].hold);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_label_exactly_when_there_is_a_job);
    RUN_TEST(test_refresh_without_a_label);
    RUN_TEST(test_words_for_changing_a_value);
    RUN_TEST(test_words_change_with_the_state);
    return UNITY_END();
}
