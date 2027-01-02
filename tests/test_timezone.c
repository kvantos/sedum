#include <stdio.h>
#include <stdlib.h>

#include "device.h"

void setUp(void) {}
void tearDown(void) {}

typedef struct {
    char name[40];
    long long utc;
    int offset, dst;
} change;

static change changes[4000];
static int count;

static void read_changes(void)
{
    FILE *f = fopen(DATA_DIR "/tz_expected.csv", "r");
    TEST_ASSERT_NOT_NULL(f);
    while (fscanf(f, "%39[^,],%lld,%d,%d\n", changes[count].name, &changes[count].utc, &changes[count].offset,
                  &changes[count].dst) == 4)
        count++;
    fclose(f);
    TEST_ASSERT_GREATER_THAN(2000, count);
}

static uint16_t zone(const char *name)
{
    uint16_t z = 0;
    TEST_ASSERT_TRUE_MESSAGE(sed_zone_find(name, &z), name);
    return z;
}

// SC-009: each place, the second before and at each change, and the time between changes.
static void test_every_change_until_2037(void)
{
    int places = 0;
    for (int i = 0; i < count; i++) {
        const change *c = &changes[i], *next = &changes[i + 1];
        bool last = i + 1 == count || strcmp(next->name, c->name) != 0;
        long long end = last ? utc_ms(2037, 1, 1, 0, 0, 0) / 1000 : next->utc;
        places += last;
        uint16_t z = zone(c->name);
        for (int part = 0; part <= 20; part++) {
            long long t = c->utc + (end - 1 - c->utc) * part / 20;
            bool dst;
            TEST_ASSERT_EQUAL_INT_MESSAGE(c->offset, sed_zone_offset(z, SED_DST_AUTO, t, &dst), c->name);
            TEST_ASSERT_EQUAL_INT_MESSAGE(c->dst, dst, c->name);
        }
    }
    TEST_ASSERT_EQUAL(sed_zone_count, places);
}

// Each ordinary local time goes to UTC and back; skipped and repeated ones follow the rule in timezone.h.
static void test_local_time_around_every_change(void)
{
    for (int i = 1; i < count; i++) {
        const change *c = &changes[i];
        if (strcmp(changes[i - 1].name, c->name) != 0) continue;
        uint16_t z = zone(c->name);
        int before = changes[i - 1].offset, after = c->offset;
        long long old_wall = c->utc + before, new_wall = c->utc + after;
        TEST_ASSERT_EQUAL_INT64(
            c->utc - 5, sed_local_to_utc(z, SED_DST_AUTO, old_wall - 5 - (after < before ? before - after : 0)) +
                            (after < before ? before - after : 0));
        if (after > before) { // skipped
            TEST_ASSERT_EQUAL_INT64(c->utc, sed_local_to_utc(z, SED_DST_AUTO, old_wall));
            TEST_ASSERT_EQUAL_INT64(c->utc, sed_local_to_utc(z, SED_DST_AUTO, new_wall - 1));
            TEST_ASSERT_EQUAL_INT64(c->utc, sed_local_to_utc(z, SED_DST_AUTO, new_wall));
        } else { // repeated: the first
            TEST_ASSERT_EQUAL_INT64(c->utc - (before - after), sed_local_to_utc(z, SED_DST_AUTO, new_wall));
            TEST_ASSERT_EQUAL_INT64(c->utc - 1, sed_local_to_utc(z, SED_DST_AUTO, old_wall - 1));
            TEST_ASSERT_EQUAL_INT64(c->utc + (before - after), sed_local_to_utc(z, SED_DST_AUTO, old_wall));
        }
    }
}

static void test_ireland_has_summer_time_in_summer(void)
{
    bool dst;
    TEST_ASSERT_EQUAL(0,
                      sed_zone_offset(zone("Europe/Dublin"), SED_DST_AUTO, utc_ms(2027, 1, 10, 0, 0, 0) / 1000, &dst));
    TEST_ASSERT_FALSE(dst);
    TEST_ASSERT_EQUAL(3600,
                      sed_zone_offset(zone("Europe/Dublin"), SED_DST_AUTO, utc_ms(2027, 7, 10, 0, 0, 0) / 1000, &dst));
    TEST_ASSERT_TRUE(dst);
}

static void test_mode_by_hand(void)
{
    bool dst;
    int64_t winter = utc_ms(2027, 1, 10, 0, 0, 0) / 1000;
    TEST_ASSERT_EQUAL(7200, sed_zone_offset(zone("Europe/Berlin"), SED_DST_ON, winter, &dst));
    TEST_ASSERT_TRUE(dst);
    TEST_ASSERT_EQUAL(3600, sed_zone_offset(zone("Europe/Berlin"), SED_DST_OFF, winter + 180 * 86400, &dst));
    TEST_ASSERT_FALSE(dst);
    TEST_ASSERT_EQUAL(10 * 3600, sed_zone_offset(zone("Asia/Tokyo"), SED_DST_ON, winter, &dst));
}

static void test_table_is_complete(void)
{
    uint16_t z = 0;
    TEST_ASSERT_FALSE(sed_zone_find("Europe/Atlantis", &z));
    TEST_ASSERT_EQUAL(0, sed_region_first[0]);
    TEST_ASSERT_EQUAL(sed_zone_count, sed_region_first[sed_region_count]);
    for (int r = 0; r < sed_region_count; r++)
        for (int i = sed_region_first[r]; i < sed_region_first[r + 1]; i++) TEST_ASSERT_EQUAL(r, sed_zones[i].region);
    for (int i = 0; i < sed_zone_count; i++) TEST_ASSERT_LESS_THAN(32, strlen(sed_zones[i].name));
}

int main(void)
{
    UNITY_BEGIN();
    read_changes();
    RUN_TEST(test_every_change_until_2037);
    RUN_TEST(test_local_time_around_every_change);
    RUN_TEST(test_ireland_has_summer_time_in_summer);
    RUN_TEST(test_mode_by_hand);
    RUN_TEST(test_table_is_complete);
    return UNITY_END();
}
