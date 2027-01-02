#include "device.h"

device dev;

int64_t utc_ms(int y, int mo, int d, int h, int mi, int s)
{
    sed_civil c = {.year = y,
                   .month = (uint8_t)mo,
                   .day = (uint8_t)d,
                   .hour = (uint8_t)h,
                   .minute = (uint8_t)mi,
                   .second = (uint8_t)s};
    return sed_seconds_from_civil(&c) * 1000;
}

void dev_send(sed_event e)
{
    e.at = dev.now;
    sed_handle(&dev.s, &e, &dev.fx);
    const sed_effects *fx = &dev.fx;
    if (fx->sound != SED_SOUND_KEEP) dev.sound = fx->sound;
    if (fx->sound == SED_SOUND_ALARM || fx->sound == SED_SOUND_TIMER) dev.sounds++;
    if (fx->redraw) dev.draws++;
    if (fx->redraw == SED_REDRAW_FULL) dev.full_draws++;
    if (fx->set_clock) dev.now = fx->clock_utc * 1000;
    if (fx->power_off) dev.off = true;
    dev.saved |= fx->save;
    for (int r = 0; r < SED_RECORDS; r++)
        if (fx->save >> r & 1) dev.stored_size[r] = sed_record_write(&dev.s, (sed_record)r, dev.stored[r]);
}

static void start(bool known, bool unexpected)
{
    dev.sound = SED_SOUND_STOP;
    dev_send((sed_event){.type = SED_EV_START, .u.start = {known, unexpected}});
}

void dev_start(int64_t at)
{
    dev = (device){.now = at};
    sed_init(&dev.s);
    start(true, false);
}

void dev_start_unset(void)
{
    dev = (device){.now = utc_ms(2000, 1, 1, 0, 0, 0)};
    sed_init(&dev.s);
    start(false, false);
}

void dev_restart(bool unexpected, int64_t off_for)
{
    bool known = dev.s.clock_known;
    dev.now += off_for;
    dev.off = false;
    sed_init(&dev.s);
    for (int r = 0; r < SED_RECORDS; r++)
        if (dev.stored_size[r])
            TEST_ASSERT_TRUE(sed_record_read(&dev.s, (sed_record)r, dev.stored[r], dev.stored_size[r]));
    start(known, unexpected);
}

void dev_until(int64_t at)
{
    while (dev.fx.next_wake <= at) {
        TEST_ASSERT_TRUE_MESSAGE(dev.fx.next_wake > dev.now, "the device asks to wake in the past");
        dev.now = dev.fx.next_wake;
        dev_send((sed_event){.type = SED_EV_TIME});
    }
    dev.now = at;
}

void dev_time(int64_t ms) { dev_until(dev.now + ms); }

void dev_down(sed_button b) { dev_send((sed_event){.type = SED_EV_BUTTON, .u.button = {b, true}}); }
void dev_up(sed_button b) { dev_send((sed_event){.type = SED_EV_BUTTON, .u.button = {b, false}}); }

void dev_hold(sed_button b, int ms)
{
    dev_down(b);
    dev_time(ms);
    dev_up(b);
}

void dev_press(sed_button b) { dev_hold(b, 80); }

void dev_press_n(sed_button b, int n)
{
    while (n-- > 0) {
        dev_press(b);
        dev_time(100);
    }
}

void dev_app(sed_app app)
{
    for (int i = 0; dev.s.nav.app != app && i < SED_APPS; i++) dev_press(FUNCT);
    TEST_ASSERT_EQUAL(app, dev.s.nav.app);
}

void dev_zone(const char *home, const char *second)
{
    TEST_ASSERT_TRUE_MESSAGE(sed_zone_find(home, &dev.s.clock.home_zone), home);
    TEST_ASSERT_TRUE_MESSAGE(sed_zone_find(second, &dev.s.clock.second_zone), second);
}

int dev_add_alarm(sed_alarm a)
{
    int n = dev.s.alarm_count++;
    dev.s.alarm[n] = a;
    dev_send((sed_event){.type = SED_EV_TIME}); // plans the next wake-up again
    return n;
}

void dev_view(sed_view *v) { sed_view_build(&dev.s, dev.now, v); }

const char *dev_row(const char *left)
{
    static sed_view v;
    dev_view(&v);
    for (int i = 0; i < v.rows; i++)
        if (strcmp(v.row[i].left, left) == 0) return v.row[i].right;
    return NULL;
}

void dev_open_field(const char *name)
{
    sed_view v;
    for (int i = 0; i < 20; i++) {
        dev_view(&v);
        TEST_ASSERT_TRUE(v.selected >= 0);
        if (strcmp(v.row[v.selected].left, name) == 0) {
            dev_press(SET);
            return;
        }
        dev_press(MINUS);
    }
    TEST_FAIL_MESSAGE(name);
}
