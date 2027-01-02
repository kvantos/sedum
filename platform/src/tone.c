#include "sedum/platform.h"

// Alarm: four quick beeps, then a pause. Timer: two long ones, lower, so that the two can be told apart.
// Times in ms: on, off, repeated count times, then a pause.
static const struct {
    uint16_t hertz, on, off, count, pause;
} patterns[] = {[SED_SOUND_ALARM] = {2700, 90, 70, 4, 500}, [SED_SOUND_TIMER] = {2000, 250, 150, 2, 700}};

int16_t sed_tone(sed_sound sound, uint8_t volume, uint32_t n, uint32_t rate)
{
    if (sound < SED_SOUND_ALARM || volume == 0) return 0;
    uint32_t beep = patterns[sound].on + patterns[sound].off;
    uint32_t round = beep * patterns[sound].count + patterns[sound].pause;
    uint32_t sample = n % (round * rate / 1000);
    uint32_t ms = (uint32_t)((uint64_t)sample * 1000 / rate);
    if (ms >= beep * patterns[sound].count || ms % beep >= patterns[sound].on) return 0;
    // A square wave is the loudest a small speaker can give. Each volume step is about 3.5 dB.
    static const int16_t level[] = {0, 800, 1200, 1800, 2700, 4000, 6000, 9000, 13500, 20000, 30000};
    bool high = (uint64_t)sample * patterns[sound].hertz * 2 / rate % 2;
    int16_t v = level[volume > 10 ? 10 : volume];
    return high ? v : (int16_t)-v;
}
