#include <string.h>

#include "sedum/platform.h"

static void measure(sed_runner *r, sed_effects *fx)
{
    const sed_platform *p = r->platform;
    sed_event e[2] = {{.type = SED_EV_CLIMATE}, {.type = SED_EV_BATTERY}};
    bool wanted[2] = {fx->measure_climate, fx->measure_battery};
    if (wanted[0])
        e[0].u.climate.present = p->climate && p->climate(&e[0].u.climate.temp_centi, &e[0].u.climate.humidity);
    if (wanted[1]) e[1].u.battery.present = p->battery && p->battery(&e[1].u.battery.percent);
    for (int i = 0; i < 2; i++) {
        if (!wanted[i]) continue;
        sed_effects more;
        e[i].at = p->now();
        sed_handle(r->state, &e[i], &more);
        // Time went on while measuring, so this may bring effects of its own.
        if (more.redraw > fx->redraw) fx->redraw = more.redraw;
        if (more.sound != SED_SOUND_KEEP) fx->sound = more.sound, fx->volume = more.volume;
        fx->save |= more.save;
        fx->next_wake = more.next_wake;
        fx->sleep = more.sleep;
    }
}

void sed_run(sed_runner *r, const sed_event *e)
{
    const sed_platform *p = r->platform;
    sed_effects fx;
    sed_handle(r->state, e, &fx);
    if (fx.set_clock) p->set_clock(fx.clock_utc);
    if (fx.measure_climate || fx.measure_battery) measure(r, &fx);
    if (fx.sound != SED_SOUND_KEEP && p->sound) p->sound(fx.sound, fx.volume);
    for (int i = 0; i < SED_RECORDS; i++) {
        if (!(fx.save >> i & 1)) continue;
        uint8_t buf[SED_RECORD_MAX];
        p->write((sed_record)i, buf, sed_record_write(r->state, (sed_record)i, buf));
    }
    if (fx.power_off) {
        memset(r->picture, 0xFF, sizeof r->picture); // e-paper keeps its picture: a stopped clock would be wrong
        p->show(r->picture, true);
        if (p->power_off) p->power_off();
        r->next_wake = SED_NEVER;
        return;
    }
    if (fx.redraw != SED_REDRAW_NONE) {
        sed_view v;
        sed_view_build(r->state, r->state->now, &v);
        sed_ui_draw(&v, r->picture);
        p->show(r->picture, fx.redraw == SED_REDRAW_FULL);
    }
    r->next_wake = fx.next_wake;
    r->sleep = fx.sleep;
}

void sed_run_start(sed_runner *r, bool clock_known, bool unexpected)
{
    if (!unexpected || !sed_state_valid(r->state)) {
        sed_init(r->state);
        for (int i = 0; i < SED_RECORDS; i++) {
            uint8_t buf[SED_RECORD_MAX];
            size_t size = 0;
            if (r->platform->read((sed_record)i, buf, &size)) sed_record_read(r->state, (sed_record)i, buf, size);
        }
    }
    sed_run(r, &(sed_event){.type = SED_EV_START, .at = r->platform->now(), .u.start = {clock_known, unexpected}});
}

void sed_run_time(sed_runner *r)
{
    int64_t now = r->platform->now();
    if (now >= r->next_wake) sed_run(r, &(sed_event){.type = SED_EV_TIME, .at = now});
}
