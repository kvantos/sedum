#include "device.h"

static uint8_t buf[SED_RECORD_MAX];

void setUp(void)
{
    dev_start(utc_ms(2027, 3, 3, 12, 0, 0));
    dev_zone("Europe/Berlin", "America/North_Dakota/New_Salem");
    for (int i = 0; i < SED_MAX_ALARMS; i++)
        dev_add_alarm((sed_alarm){.enabled = i & 1,
                                  .hour = (uint8_t)(i + 5),
                                  .minute = 30,
                                  .repeat = (uint8_t)(i % SED_REPEATS),
                                  .weekdays = 0x15,
                                  .month_day = 31,
                                  .year = 2028,
                                  .month = 2,
                                  .day = 29});
}
void tearDown(void) {}

static void test_round_trip(void)
{
    dev.s.timer[1].state = SED_TIMER_RUNNING;
    dev.s.timer[1].end = 123456789012;
    dev.s.timer[2].state = SED_TIMER_PAUSED;
    dev.s.timer[2].remaining = 4321;
    dev.s.correction = -777;
    sed_state back;
    sed_init(&back);
    for (int r = 0; r < SED_RECORDS; r++) {
        size_t n = sed_record_write(&dev.s, (sed_record)r, buf);
        TEST_ASSERT_LESS_OR_EQUAL(SED_RECORD_MAX, n);
        TEST_ASSERT_TRUE(sed_record_read(&back, (sed_record)r, buf, n));
    }
    TEST_ASSERT_EQUAL_MEMORY(&dev.s.clock, &back.clock, sizeof back.clock);
    TEST_ASSERT_EQUAL_MEMORY(&dev.s.device, &back.device, sizeof back.device);
    TEST_ASSERT_EQUAL_MEMORY(&dev.s.alarm, &back.alarm, sizeof back.alarm);
    TEST_ASSERT_EQUAL_MEMORY(&dev.s.timer, &back.timer, sizeof back.timer);
    TEST_ASSERT_EQUAL_INT64(-777, back.correction);
}

static void fix_checksum(size_t n)
{
    uint32_t crc = ~0u;
    for (size_t i = 0; i < n - 4; i++) {
        crc ^= buf[i];
        for (int b = 0; b < 8; b++) crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320u : 0);
    }
    crc = ~crc;
    for (int i = 0; i < 4; i++) buf[n - 4 + (size_t)i] = (uint8_t)(crc >> (8 * i));
}

// The first simulator stored no clock face and no turned picture.
static void test_records_of_the_first_simulator(void)
{
    sed_state s;
    sed_init(&s);
    size_t n = sed_record_write(&dev.s, SED_REC_CLOCK, buf) - 1;
    fix_checksum(n);
    TEST_ASSERT_TRUE(sed_record_read(&s, SED_REC_CLOCK, buf, n));
    TEST_ASSERT_EQUAL(dev.s.clock.home_zone, s.clock.home_zone);
    TEST_ASSERT_EQUAL(SED_FACE_DIGITAL, s.clock.face);
    n = sed_record_write(&dev.s, SED_REC_DEVICE, buf) - 1;
    fix_checksum(n);
    TEST_ASSERT_TRUE(sed_record_read(&s, SED_REC_DEVICE, buf, n));
    TEST_ASSERT_EQUAL(dev.s.device.volume, s.device.volume);
    TEST_ASSERT_EQUAL(dev.s.device.snooze_minutes, s.device.snooze_minutes);
    TEST_ASSERT_EQUAL(0, s.device.turned);
}

static void test_any_damage_is_noticed(void)
{
    for (int r = 0; r < SED_RECORDS; r++) {
        size_t n = sed_record_write(&dev.s, (sed_record)r, buf);
        sed_state s;
        sed_init(&s);
        sed_state untouched = s;
        for (size_t i = 0; i < n; i++) {
            buf[i] ^= 0x10;
            TEST_ASSERT_FALSE(sed_record_read(&s, (sed_record)r, buf, n));
            buf[i] ^= 0x10;
            TEST_ASSERT_FALSE(sed_record_read(&s, (sed_record)r, buf, i));
        }
        TEST_ASSERT_FALSE(sed_record_read(&s, (sed_record)((r + 1) % SED_RECORDS), buf, n));
        TEST_ASSERT_EQUAL_MEMORY(&untouched, &s, sizeof s);
    }
}

static void test_unknown_version_and_wrong_values(void)
{
    sed_state s;
    sed_init(&s);
    size_t n = sed_record_write(&dev.s, SED_REC_DEVICE, buf);
    fix_checksum(n);
    TEST_ASSERT_TRUE(sed_record_read(&s, SED_REC_DEVICE, buf, n));
    buf[0] = 99;
    fix_checksum(n);
    TEST_ASSERT_FALSE(sed_record_read(&s, SED_REC_DEVICE, buf, n));
    buf[0] = 1;
    buf[2] = 11; // volume
    fix_checksum(n);
    TEST_ASSERT_FALSE(sed_record_read(&s, SED_REC_DEVICE, buf, n));
}

static void test_alarm_on_an_impossible_date(void)
{
    sed_state s;
    sed_init(&s);
    dev.s.alarm[3].year = 2027; // 2027-02-29
    size_t n = sed_record_write(&dev.s, SED_REC_ALARMS, buf);
    TEST_ASSERT_FALSE(sed_record_read(&s, SED_REC_ALARMS, buf, n));
    TEST_ASSERT_EQUAL(0, s.alarm_count);
}

static void test_zone_that_no_longer_exists(void)
{
    sed_state s;
    sed_init(&s);
    size_t n = sed_record_write(&dev.s, SED_REC_CLOCK, buf);
    buf[3] = 'x';
    fix_checksum(n);
    TEST_ASSERT_FALSE(sed_record_read(&s, SED_REC_CLOCK, buf, n));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_round_trip);
    RUN_TEST(test_records_of_the_first_simulator);
    RUN_TEST(test_any_damage_is_noticed);
    RUN_TEST(test_unknown_version_and_wrong_values);
    RUN_TEST(test_alarm_on_an_impossible_date);
    RUN_TEST(test_zone_that_no_longer_exists);
    return UNITY_END();
}
