// A device made of nothing but the core: it obeys the effects and wakes when asked to.
#pragma once

#include <string.h>

#include "sedum/calendar.h"
#include "sedum/faces.h"
#include "sedum/sedum.h"
#include "sedum/timezone.h"
#include "sedum/view.h"
#include "unity.h"

#define SECOND 1000
#define MINUTE (60 * SECOND)
#define HOUR   (60 * MINUTE)
#define DAY    (24LL * HOUR)
#define FUNCT  SED_BTN_FUNCT
#define PLUS   SED_BTN_PLUS
#define MINUS  SED_BTN_MINUS
#define SET    SED_BTN_SET

// Numbers of the faces in ui/faces
enum { NUMBER_DIGITAL, NUMBER_HANDS_12, NUMBER_HANDS_24, NUMBER_ONE_HAND_12, NUMBER_ONE_HAND_24 };

typedef struct {
    sed_state s;
    sed_effects fx;  // of the last event
    int64_t now;     // the clock chip, ms UTC
    sed_sound sound; // what is playing, or SED_SOUND_STOP
    int sounds;      // alerts started
    int draws, full_draws;
    uint8_t saved;
    bool off;
    uint8_t stored[SED_RECORDS][SED_RECORD_MAX];
    size_t stored_size[SED_RECORDS];
} device;

extern device dev;

int64_t utc_ms(int y, int mo, int d, int h, int mi, int s);
void dev_start(int64_t at);                         // new device, clock set, everything else as delivered
void dev_start_unset(void);                         // new device that has never been set
void dev_restart(bool unexpected, int64_t off_for); // only the stored records survive
void dev_send(sed_event e);
void dev_time(int64_t ms); // time passes; the device wakes whenever it wants to
void dev_until(int64_t at);
void dev_down(sed_button b);
void dev_up(sed_button b);
void dev_press(sed_button b);
void dev_press_n(sed_button b, int n);
void dev_hold(sed_button b, int ms);
void dev_app(sed_app app); // with FUNCT
void dev_zone(const char *home, const char *second);
int dev_add_alarm(sed_alarm a); // straight into the state
void dev_view(sed_view *v);
const char *dev_row(const char *left); // right side of the row with this left side on the current screen
void dev_open_field(const char *name); // moves to the field in the current list and opens it

#define CHECK_TEXT(expected, member)                                                                                   \
    do {                                                                                                               \
        sed_view v_;                                                                                                   \
        dev_view(&v_);                                                                                                 \
        TEST_ASSERT_EQUAL_STRING(expected, v_.member);                                                                 \
    } while (0)
