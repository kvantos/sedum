// SC-010: in every language, nothing is cut off, nothing overlaps, and the fonts have every character.
#include <stdio.h>

#include "layout.h"
#include "scenes.h"
#include "sedum/i18n.h"

void setUp(void) {}
void tearDown(void) {}

static int faults;

static void draw(const char *name, int language)
{
    sed_view v;
    dev_view(&v);
    sed_ui_draw(&v, NULL);
    if (!sed_ui_faults()) return;
    faults++;
    printf("%s in %s: %s\n", name, sed_language_name((uint8_t)language), sed_ui_fault_text());
}

static void test_every_scene(void)
{
    faults = 0;
    for (int l = 0; l < SED_LANGS; l++) {
        for (int i = 0; i < scene_count; i++) {
            scene_start(&scenes[i], (sed_language)l);
            for (int t = 0; t < 4; t++) { // other labels share a row in each
                dev.s.device.turned = (uint8_t)t;
                draw(scenes[i].name, l);
            }
        }
    }
    TEST_ASSERT_EQUAL(0, faults);
}

// Every place as both zones, on Main with the longest times, in the list and in the editor.
static void test_every_place(void)
{
    faults = 0;
    for (int l = 0; l < SED_LANGS; l++) {
        for (uint16_t z = 0; z < sed_zone_count; z++) {
            scene_start(&scenes[0], (sed_language)l);
            dev.s.clock.hour12 = true;
            dev.s.clock.home_zone = dev.s.clock.second_zone = z;
            draw(sed_zones[z].name, l);
            dev.s.clock.face = NUMBER_HANDS_12;
            dev.s.nav.look = SED_LOOK_INFO;
            draw(sed_zones[z].name, l);
            dev.s.nav.look = SED_LOOK_FACE;
            dev.s.nav.mode = SED_MODE_LIST;
            draw(sed_zones[z].name, l);
            dev.s.nav.row = 3;
            draw(sed_zones[z].name, l);
            dev_press(SET);
            if (dev.s.nav.mode == SED_MODE_EDIT && z) dev_press(SET);
            draw(sed_zones[z].name, l);
        }
    }
    TEST_ASSERT_EQUAL(0, faults);
}

// Every month with a two-digit day, on every face and in the bar, with the longest time and every symbol.
static void test_every_month(void)
{
    faults = 0;
    for (int l = 0; l < SED_LANGS; l++) {
        for (int month = 1; month <= 12; month++) {
            dev_start(utc_ms(2027, month, 28, 22, 58, 0));
            dev_zone("Europe/Berlin", "America/New_York"); // both have DST in summer
            dev.s.clock.language = (uint8_t)l;
            dev.s.clock.hour12 = true;
            dev.s.device.update_interval = SED_UPDATE_5_MIN;
            dev_send((sed_event){.type = SED_EV_RADIO, .u.radio = {true, true}});
            dev_send((sed_event){.type = SED_EV_BATTERY, .u.battery = {true, 100}});
            dev_send((sed_event){.type = SED_EV_CLIMATE, .u.climate = {true, -1240, 100}});
            dev_add_alarm(
                (sed_alarm){.enabled = true, .hour = 22, .minute = 58, .repeat = SED_MONTHLY, .month_day = 27});
            for (int f = 0; f < sed_face_count; f++) {
                dev.s.clock.face = sed_faces[f].number;
                for (int t = 0; t < 8; t++) {
                    dev.s.device.turned = (uint8_t)(t % 4);
                    dev.s.nav.look = t >= 4 ? SED_LOOK_INFO : SED_LOOK_FACE;
                    draw("a face", l);
                }
            }
            dev.s.nav.look = SED_LOOK_FACE;
            dev_press(PLUS);
            for (int t = 0; t < 4; t++) {
                dev.s.device.turned = (uint8_t)t;
                draw("the calendar", l);
            }
            dev_press_n(FUNCT, 2);
            draw("the bar", l);
        }
    }
    TEST_ASSERT_EQUAL(0, faults);
}

int main(void)
{
    UNITY_BEGIN();
    sed_ui_init(&layout);
    RUN_TEST(test_every_scene);
    RUN_TEST(test_every_place);
    RUN_TEST(test_every_month);
    return UNITY_END();
}
