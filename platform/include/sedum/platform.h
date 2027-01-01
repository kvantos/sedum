// What a board or the simulator provides, and the runner that connects it with the core.
// See specs/001-daily-clock/contracts/platform.md. An absent part is a NULL function.
#pragma once

#include "sedum/sedum.h"
#include "sedum/ui.h"

typedef struct {
    int64_t (*now)(void);                 // the clock chip, ms UTC
    void (*set_clock)(int64_t utc);       // seconds
    void (*show)(const uint8_t *picture, bool full);
    bool (*read)(sed_record r, uint8_t buf[SED_RECORD_MAX], size_t *size);
    void (*write)(sed_record r, const uint8_t *buf, size_t size);
    bool (*climate)(int16_t *temp_centi, uint8_t *humidity);
    bool (*battery)(uint8_t *percent);
    void (*sound)(sed_sound sound, uint8_t volume); // a pattern plays until SED_SOUND_STOP
    void (*power_off)(void);
} sed_platform;

typedef struct {
    const sed_platform *platform;
    sed_state *state;  // on the device in the memory kept during deep sleep
    int64_t next_wake; // chip ms, or SED_NEVER
    sed_sleep sleep;
    uint8_t picture[SED_PICTURE_BYTES];
} sed_runner;

// Loads the records unless the state was kept, then sends START.
void sed_run_start(sed_runner *r, bool clock_known, bool unexpected);
// Sends an event and carries out everything that follows from it.
void sed_run(sed_runner *r, const sed_event *e);
// TIME event, if the requested moment has come.
void sed_run_time(sed_runner *r);

// The alert sounds, calculated. Gives sample number n of a pattern, which then repeats by itself.
int16_t sed_tone(sed_sound sound, uint8_t volume, uint32_t n, uint32_t rate);
