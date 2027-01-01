#include <stdio.h>

#include "device.h"
#include "sedum/i18n.h"

void setUp(void) {}
void tearDown(void) {}

static void test_lookup(void)
{
    TEST_ASSERT_EQUAL_STRING("Будильники", sed_tr(SED_LANG_RU, "Alarms"));
    TEST_ASSERT_EQUAL_STRING("Stoppuhr", sed_tr(SED_LANG_DE, "Stopwatch"));
    TEST_ASSERT_EQUAL_STRING("Alarms", sed_tr(SED_LANG_EN, "Alarms"));
}

static void test_context(void)
{
    TEST_ASSERT_EQUAL_STRING("Non", sed_tr(SED_LANG_FR, NC_("alarm", "Off")));
    TEST_ASSERT_EQUAL_STRING("Off", sed_tr(SED_LANG_EN, NC_("alarm", "Off"))); // without the context
}

static void test_missing_text_appears_in_english(void)
{
    TEST_ASSERT_EQUAL_STRING("No such text", sed_tr(SED_LANG_RU, "No such text"));
    TEST_ASSERT_EQUAL_STRING("No such text", sed_tr(SED_LANG_RU, NC_("button", "No such text")));
    TEST_ASSERT_EQUAL_STRING("Alarms", sed_tr(SED_LANGS, "Alarms")); // unknown language
}

static void test_tables_are_sorted_and_equally_complete(void)
{
    for (int l = SED_LANG_RU; l < SED_LANGS; l++) {
        TEST_ASSERT_EQUAL(sed_translation_count[SED_LANG_RU], sed_translation_count[l]);
        for (int i = 1; i < sed_translation_count[l]; i++)
            TEST_ASSERT_TRUE(strcmp(sed_translations[l][i - 1].id, sed_translations[l][i].id) < 0);
    }
}

static void test_choice_is_kept(void)
{
    dev_start(utc_ms(2027, 1, 1, 12, 0, 0));
    dev_hold(SET, 3000);
    dev_open_field("Language");
    dev_press_n(MINUS, 1);
    dev_press(SET);
    dev_restart(false, HOUR);
    TEST_ASSERT_EQUAL(SED_LANG_DE, dev.s.clock.language);
    CHECK_TEXT("Kein Wecker gestellt", alarm);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_lookup);
    RUN_TEST(test_context);
    RUN_TEST(test_missing_text_appears_in_english);
    RUN_TEST(test_tables_are_sorted_and_equally_complete);
    RUN_TEST(test_choice_is_kept);
    return UNITY_END();
}
