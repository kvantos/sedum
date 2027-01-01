// The part between the core and a board, with a pretended board.
#include <stdlib.h>

#include "device.h"
#include "layout.h"
#include "sedum/platform.h"

static struct {
    int64_t now;
    uint8_t stored[SED_RECORDS][SED_RECORD_MAX];
    size_t size[SED_RECORDS];
    int shows, full, climates;
    bool white, off, damage;
    sed_sound sound;
} board;

static int64_t now(void) { return board.now; }
static void set_clock(int64_t utc) { board.now = utc * 1000; }
static void power_off(void) { board.off = true; }
static void sound(sed_sound s, uint8_t volume) { board.sound = volume ? s : SED_SOUND_STOP; }

static void show(const uint8_t *picture, bool full)
{
    board.shows++;
    board.full += full;
    board.white = true;
    for (int i = 0; i < SED_PICTURE_BYTES; i++) board.white &= picture[i] == 0xFF;
}

static bool read_record(sed_record r, uint8_t buf[SED_RECORD_MAX], size_t *size)
{
    memcpy(buf, board.stored[r], board.size[r]);
    if (board.damage) buf[3] ^= 1;
    *size = board.size[r];
    return *size > 0;
}

static void write_record(sed_record r, const uint8_t *buf, size_t size)
{
    memcpy(board.stored[r], buf, size);
    board.size[r] = size;
}

static bool climate(int16_t *centi, uint8_t *humidity)
{
    board.climates++;
    board.now += 20; // measuring takes time
    *centi = 2000;
    *humidity = 50;
    return true;
}

static sed_state state;
static const sed_platform parts = {.now = now,
                                   .set_clock = set_clock,
                                   .show = show,
                                   .read = read_record,
                                   .write = write_record,
                                   .climate = climate,
                                   .sound = sound,
                                   .power_off = power_off};
static sed_runner runner = {.platform = &parts, .state = &state};

void setUp(void)
{
    memset(&board, 0, sizeof board);
    board.now = utc_ms(2027, 1, 1, 12, 0, 30);
    sed_run_start(&runner, true, false);
}
void tearDown(void) {}

static void press(sed_button b, int ms)
{
    sed_run(&runner, &(sed_event){.type = SED_EV_BUTTON, .at = board.now, .u.button = {b, true}});
    for (int64_t end = board.now + ms; board.now < end;) {
        board.now = runner.next_wake < end ? runner.next_wake : end;
        sed_run_time(&runner);
    }
    sed_run(&runner, &(sed_event){.type = SED_EV_BUTTON, .at = board.now, .u.button = {b, false}});
}

static void test_start_measures_before_the_first_picture(void)
{
    TEST_ASSERT_EQUAL(1, board.shows);
    TEST_ASSERT_EQUAL(1, board.full);
    TEST_ASSERT_TRUE(state.status.climate_present);
    TEST_ASSERT_FALSE(state.status.battery_present); // this board cannot measure it
    TEST_ASSERT_EQUAL_INT64(utc_ms(2027, 1, 1, 12, 1, 0), runner.next_wake);
}

static void test_minute_reached_while_measuring(void)
{
    board.now = utc_ms(2027, 1, 1, 12, 0, 59) + 990;
    press(SET, 5); // REFRESH; measuring ends after the minute
    TEST_ASSERT_TRUE(runner.next_wake > board.now);
    sed_view v;
    sed_view_build(&state, state.now, &v);
    TEST_ASSERT_EQUAL_STRING("12:01", v.time);
}

static void change_volume(void)
{
    press(SET, 3000);
    for (int i = 0; i < 10; i++) press(MINUS, 50);
    press(SET, 50);
    press(PLUS, 50);
    press(SET, 50);
    TEST_ASSERT_EQUAL(7, state.device.volume);
}

static void test_settings_survive_switching_off(void)
{
    change_volume();
    sed_run_start(&runner, true, false);
    TEST_ASSERT_EQUAL(7, state.device.volume);
}

static void test_damaged_records_give_starting_values(void)
{
    change_volume();
    board.damage = true;
    sed_run_start(&runner, true, false);
    TEST_ASSERT_EQUAL(6, state.device.volume);
}

static void test_unexpected_restart_with_and_without_the_kept_state(void)
{
    state.nav.app = SED_APP_TIMERS;
    press(PLUS, 50);
    int64_t end = state.timer[0].end;
    sed_run_start(&runner, true, true);
    TEST_ASSERT_EQUAL_INT64(end, state.timer[0].end);
    memset(&state, 0x5A, sizeof state);
    sed_run_start(&runner, true, true);
    TEST_ASSERT_EQUAL_INT64(end, state.timer[0].end); // from the record
}

static void test_switching_off_leaves_an_empty_screen(void)
{
    press(SET, 3000);
    press(PLUS, 50); // the last field
    press(SET, 50);
    TEST_ASSERT_FALSE(board.off);
    sed_run(&runner,
            &(sed_event){.type = SED_EV_BUTTON, .at = board.now, .u.button = {SET, true}}); // no power for more
    TEST_ASSERT_TRUE(board.off && board.white);
    TEST_ASSERT_EQUAL_INT64(SED_NEVER, runner.next_wake);
}

static void test_tones(void)
{
    const uint32_t rate = 16000;
    for (int s = SED_SOUND_ALARM; s <= SED_SOUND_TIMER; s++) {
        int loud = 0, changes = 0;
        for (uint32_t n = 0; n < 3 * rate; n++) {
            TEST_ASSERT_EQUAL(0, sed_tone((sed_sound)s, 0, n, rate)); // muted
            int16_t v = sed_tone((sed_sound)s, 10, n, rate);
            loud += v != 0;
            changes += n > 0 && v != 0 && v == -sed_tone((sed_sound)s, 10, n - 1, rate);
            TEST_ASSERT_LESS_THAN(abs(v) + 1, abs(sed_tone((sed_sound)s, 3, n, rate)));
        }
        TEST_ASSERT_TRUE(loud > (int)rate / 2 && loud < 2 * (int)rate); // beeps with pauses
        TEST_ASSERT_GREATER_THAN(2000, changes);
    }
    TEST_ASSERT_EQUAL(0, sed_tone(SED_SOUND_STOP, 10, 5, rate));
}

int main(void)
{
    UNITY_BEGIN();
    sed_ui_init(&layout);
    RUN_TEST(test_start_measures_before_the_first_picture);
    RUN_TEST(test_minute_reached_while_measuring);
    RUN_TEST(test_settings_survive_switching_off);
    RUN_TEST(test_damaged_records_give_starting_values);
    RUN_TEST(test_unexpected_restart_with_and_without_the_kept_state);
    RUN_TEST(test_switching_off_leaves_an_empty_screen);
    RUN_TEST(test_tones);
    return UNITY_END();
}
