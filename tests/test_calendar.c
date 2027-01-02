#include <time.h>

#include "device.h"

void setUp(void) {}
void tearDown(void) {}

static void test_every_day_agrees_with_the_c_library(void)
{
    for (int32_t day = sed_days_from_date(1999, 12, 1); day < sed_days_from_date(2101, 1, 1); day++) {
        time_t t = (time_t)day * 86400 + 86399;
        struct tm tm;
        gmtime_r(&t, &tm);
        sed_civil c = sed_civil_from_seconds(t);
        TEST_ASSERT_EQUAL(tm.tm_year + 1900, c.year);
        TEST_ASSERT_EQUAL(tm.tm_mon + 1, c.month);
        TEST_ASSERT_EQUAL(tm.tm_mday, c.day);
        TEST_ASSERT_EQUAL((tm.tm_wday + 6) % 7, c.weekday);
        TEST_ASSERT_EQUAL(23, c.hour);
        TEST_ASSERT_EQUAL(59, c.second);
        TEST_ASSERT_EQUAL_INT64(t, sed_seconds_from_civil(&c));
    }
}

static void test_days_in_month(void)
{
    TEST_ASSERT_EQUAL(29, sed_days_in_month(2028, 2));
    TEST_ASSERT_EQUAL(28, sed_days_in_month(2027, 2));
    TEST_ASSERT_EQUAL(28, sed_days_in_month(2100, 2));
    TEST_ASSERT_EQUAL(29, sed_days_in_month(2000, 2));
    TEST_ASSERT_EQUAL(30, sed_days_in_month(2027, 11));
}

static void test_valid_dates(void)
{
    TEST_ASSERT_TRUE(sed_date_valid(2028, 2, 29));
    TEST_ASSERT_FALSE(sed_date_valid(2027, 2, 29));
    TEST_ASSERT_FALSE(sed_date_valid(2027, 13, 1));
    TEST_ASSERT_FALSE(sed_date_valid(2027, 0, 1));
    TEST_ASSERT_FALSE(sed_date_valid(1970, 1, 1));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_every_day_agrees_with_the_c_library);
    RUN_TEST(test_days_in_month);
    RUN_TEST(test_valid_dates);
    return UNITY_END();
}
