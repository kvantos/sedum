// The device on a PC: the same core and screens, with a window, keys, files and the PC's sound.
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "layout.h"
#include "live.h"
#include "sedum/platform.h"
#include "storage.h"

#define ZOOM  3
#define SIDE  90 // room for the buttons beside the screen
#define EDGE  20
#define WIN_W (SED_WIDTH * ZOOM + 2 * SIDE)
#define WIN_H (SED_HEIGHT * ZOOM + 2 * EDGE)
#define RATE  44100

static const char help[] =
    "Sedum simulator\n"
    "  F  Up  Down  S      the buttons FUNCT, +, -, SET (hold them as on the device; a mouse works too)\n"
    "  T                   time runs 1, 10, 60 or 600 times as fast\n"
    "  J                   jump to 5 seconds before the next alarm, timer or snooze\n"
    "  C                   next temperature, or no sensor\n"
    "  B                   next battery level, or no measurement\n"
    "  W  L                Wi-Fi and Bluetooth symbols\n"
    "  R                   unexpected restart     P  the same after removing the battery (clock is lost)\n"
    "  Esc                 quit\n"
    "Options: --data FOLDER (settings, default sim-data)   --keys \"SCRIPT\" (see quickstart.md)\n";

// ---- the simulated clock chip: PC time, moved and sped up ----

static struct {
    int64_t base;  // chip ms at the PC moment below
    uint64_t real; // SDL ticks
    int speed;
    bool known;
} chip = {.speed = 1};

static bool scripted; // time then moves only by the script
static int64_t script_time;

static uint64_t ticks(void) { return scripted ? (uint64_t)script_time : SDL_GetTicks64(); }
static int64_t now(void) { return chip.base + (int64_t)(ticks() - chip.real) * chip.speed; }

static void move_clock(int64_t to)
{
    chip.base = to;
    chip.real = ticks();
}

static void store_clock(void)
{
    // The chip goes on while the simulator is closed, like the real one while the device is off.
    int64_t ahead = now() - (int64_t)time(NULL) * 1000;
    if (chip.known && !scripted) storage_write("clock", &ahead, sizeof ahead);
}

static void load_clock(void)
{
    int64_t ahead;
    size_t size;
    chip.known = !scripted && storage_read("clock", &ahead, sizeof ahead, &size) && size == sizeof ahead;
    move_clock(chip.known ? (int64_t)time(NULL) * 1000 + ahead : 946684800000); // the chip starts in the year 2000
}

static void set_clock(int64_t utc)
{
    move_clock(utc * 1000);
    chip.known = true;
    store_clock();
}

// ---- window ----

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *screen;
static uint8_t shown[SED_PICTURE_BYTES];
static bool pressed[SED_BTN_COUNT], is_off;
static const char *const button_names[SED_BTN_COUNT] = {"F", "+", "-", "S"};

static SDL_Rect button_place(int b)
{
    return (SDL_Rect){layout.button[b].right ? WIN_W - SIDE + 14 : 24,
                      layout.button[b].bottom ? WIN_H - EDGE - 110 : EDGE + 30, SIDE - 38, 80};
}

// Letters for the buttons, 5 by 5 points each.
static void draw_letter(const char *name, SDL_Rect place)
{
    static const struct {
        char c;
        uint8_t rows[5];
    } letters[] = {
        {'F', {31, 16, 30, 16, 16}}, {'+', {4, 4, 31, 4, 4}}, {'-', {0, 0, 31, 0, 0}}, {'S', {15, 16, 14, 1, 30}}};
    for (size_t i = 0; i < SDL_arraysize(letters); i++) {
        if (letters[i].c != name[0]) continue;
        for (int y = 0; y < 5; y++)
            for (int x = 0; x < 5; x++)
                if (letters[i].rows[y] >> (4 - x) & 1)
                    SDL_RenderFillRect(renderer, &(SDL_Rect){place.x + place.w / 2 - 12 + x * 5,
                                                             place.y + place.h / 2 - 12 + y * 5, 5, 5});
    }
}

static void draw_window(bool inverted)
{
    if (!renderer) return;
    uint32_t *pixels;
    int pitch;
    SDL_LockTexture(screen, NULL, (void **)&pixels, &pitch);
    for (int y = 0; y < SED_HEIGHT; y++)
        for (int x = 0; x < SED_WIDTH; x++) {
            bool white = (shown[y * 25 + x / 8] >> (7 - x % 8) & 1) != inverted;
            pixels[y * pitch / 4 + x] = white ? 0xFFE4E4DE : 0xFF202024;
        }
    SDL_UnlockTexture(screen);
    SDL_SetRenderDrawColor(renderer, 70, 78, 74, 255);
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, screen, NULL, &(SDL_Rect){SIDE, EDGE, SED_WIDTH * ZOOM, SED_HEIGHT * ZOOM});
    for (int b = 0; b < SED_BTN_COUNT; b++) {
        SDL_Rect r = button_place(b);
        SDL_SetRenderDrawColor(renderer, pressed[b] ? 230 : 150, pressed[b] ? 190 : 160, pressed[b] ? 90 : 155, 255);
        SDL_RenderFillRect(renderer, &r);
        SDL_SetRenderDrawColor(renderer, 30, 34, 32, 255);
        draw_letter(button_names[b], r);
    }
    SDL_RenderPresent(renderer);
}

static void show(const uint8_t *picture, bool full)
{
    memcpy(shown, picture, sizeof shown);
    if (full && renderer) { // e-paper flashes when it is drawn completely
        draw_window(true);
        SDL_Delay(120);
    }
    draw_window(false);
}

static void update_title(void)
{
    if (!window) return;
    char title[96];
    snprintf(title, sizeof title, "Sedum%s%s", is_off ? " - switched off, press S" : "",
             chip.speed > 1 ? " - time x" : "");
    if (chip.speed > 1) snprintf(title + strlen(title), sizeof title - strlen(title), "%d", chip.speed);
    SDL_SetWindowTitle(window, title);
}

// ---- sound ----

static SDL_AudioDeviceID audio;
static sed_sound playing;
static uint8_t play_volume;
static uint32_t play_position;

static void fill_audio(void *user, uint8_t *stream, int bytes)
{
    (void)user;
    int16_t *out = (int16_t *)(void *)stream;
    for (int i = 0; i < bytes / 2; i++)
        out[i] = (int16_t)(sed_tone(playing, play_volume, play_position++, RATE) / 4); // PC speakers are loud
}

static void sound(sed_sound s, uint8_t volume)
{
    if (scripted)
        printf("sound %s, volume %d\n",
               s == SED_SOUND_STOP    ? "stops"
               : s == SED_SOUND_ALARM ? "alarm"
                                      : "timer",
               volume);
    if (!audio) return;
    SDL_LockAudioDevice(audio);
    playing = s;
    play_volume = volume;
    play_position = 0;
    SDL_UnlockAudioDevice(audio);
    SDL_PauseAudioDevice(audio, s == SED_SOUND_STOP);
}

// ---- sensors and storage ----

static const int16_t temperatures[] = {2150, 2875, 50, -1240, INT16_MIN};
static const int16_t batteries[] = {85, 42, 15, 3, 100, -1};
static size_t temperature_now, battery_now;

static bool climate(int16_t *centi, uint8_t *humidity)
{
    *centi = temperatures[temperature_now];
    *humidity = 45;
    return *centi != INT16_MIN;
}

static bool battery(uint8_t *percent)
{
    *percent = (uint8_t)batteries[battery_now];
    return batteries[battery_now] >= 0;
}

static const char *const record_names[SED_RECORDS] = {"clock-settings", "device-settings", "alarms", "timers"};

static bool read_record(sed_record r, uint8_t buf[SED_RECORD_MAX], size_t *size)
{
    return storage_read(record_names[r], buf, SED_RECORD_MAX, size);
}

static void write_record(sed_record r, const uint8_t *buf, size_t size) { storage_write(record_names[r], buf, size); }

static void power_off(void)
{
    is_off = true;
    update_title();
}

static const sed_platform platform = {.now = now,
                                      .set_clock = set_clock,
                                      .show = show,
                                      .read = read_record,
                                      .write = write_record,
                                      .climate = climate,
                                      .battery = battery,
                                      .sound = sound,
                                      .power_off = power_off};
static sed_state state;
static sed_runner runner = {.platform = &platform, .state = &state};
static bool wifi, bluetooth;

// ---- input ----

static void button(int b, bool down)
{
    if (pressed[b] == down) return;
    pressed[b] = down;
    if (is_off) {
        if (b == SED_BTN_SET && down) {
            is_off = false;
            update_title();
            sed_run_start(&runner, chip.known, false);
        }
    } else {
        sed_run(&runner, &(sed_event){.type = SED_EV_BUTTON, .at = now(), .u.button = {(sed_button)b, down}});
    }
    draw_window(false);
}

static void draw_again(void)
{
    sed_view v;
    sed_view_build(&state, now(), &v);
    sed_ui_draw(&v, runner.picture);
    show(runner.picture, false);
}

static void measure_again(void)
{
    sed_event e = {.type = SED_EV_CLIMATE, .at = now()};
    e.u.climate.present = climate(&e.u.climate.temp_centi, &e.u.climate.humidity);
    sed_run(&runner, &e);
    e = (sed_event){.type = SED_EV_BATTERY, .at = now()};
    e.u.battery.present = battery(&e.u.battery.percent);
    sed_run(&runner, &e);
    draw_again();
}

static void jump(void)
{
    int64_t t = sed_next_alert(&state);
    if (t == SED_NEVER) {
        printf("No alarm, timer or snooze to jump to\n");
        return;
    }
    if (t - 5000 <= now()) return;
    move_clock(t - 5000);
    store_clock();
    sed_run_time(&runner);
}

static void restart(bool clock_lost)
{
    if (clock_lost) {
        chip.known = false;
        move_clock(946684800000);
    }
    sound(SED_SOUND_STOP, 0);
    sed_run_start(&runner, chip.known, !clock_lost);
}

static void key(int c)
{
    static const int speeds[] = {1, 10, 60, 600};
    if (is_off) return;
    switch (c) {
    case 't':
        for (size_t i = 0; i < SDL_arraysize(speeds); i++) {
            if (speeds[i] != chip.speed) continue;
            move_clock(now());
            chip.speed = speeds[(i + 1) % SDL_arraysize(speeds)];
            break;
        }
        update_title();
        break;
    case 'j': jump(); break;
    case 'c': temperature_now = (temperature_now + 1) % SDL_arraysize(temperatures), measure_again(); break;
    case 'b': battery_now = (battery_now + 1) % SDL_arraysize(batteries), measure_again(); break;
    case 'w':
    case 'l':
        if (c == 'w') wifi = !wifi;
        else bluetooth = !bluetooth;
        sed_run(&runner, &(sed_event){.type = SED_EV_RADIO, .at = now(), .u.radio = {wifi, bluetooth}});
        break;
    case 'r': restart(false); break;
    case 'p': restart(true); break;
    default: break;
    }
}

static int button_of_key(SDL_Keycode k)
{
    return k == SDLK_f      ? SED_BTN_FUNCT
           : k == SDLK_UP   ? SED_BTN_PLUS
           : k == SDLK_DOWN ? SED_BTN_MINUS
           : k == SDLK_s    ? SED_BTN_SET
                            : -1;
}

static bool handle(const SDL_Event *e)
{
    if (e->type == SDL_QUIT) return false;
    if (e->type == SDL_WINDOWEVENT && e->window.event == SDL_WINDOWEVENT_EXPOSED) draw_window(false);
    if (e->type == SDL_KEYDOWN && !e->key.repeat) {
        if (e->key.keysym.sym == SDLK_ESCAPE) return false;
        int b = button_of_key(e->key.keysym.sym);
        if (b >= 0) button(b, true);
        else key(e->key.keysym.sym);
    }
    if (e->type == SDL_KEYUP && button_of_key(e->key.keysym.sym) >= 0) button(button_of_key(e->key.keysym.sym), false);
    if (e->type == SDL_MOUSEBUTTONDOWN) {
        for (int b = 0; b < SED_BTN_COUNT; b++) {
            SDL_Rect r = button_place(b);
            if (SDL_PointInRect(&(SDL_Point){e->button.x, e->button.y}, &r)) button(b, true);
        }
    }
    if (e->type == SDL_MOUSEBUTTONUP)
        for (int b = 0; b < SED_BTN_COUNT; b++) button(b, false);
    return true;
}

// ---- script: for demonstrations and for checking the simulator without a window ----

static void pass(int64_t ms)
{
    int64_t end = script_time + ms;
    while (script_time < end) {
        int64_t wait = runner.next_wake == SED_NEVER ? end - script_time : runner.next_wake - now();
        if (wait < 1) wait = 1;
        script_time = script_time + wait < end ? script_time + wait : end;
        if (!is_off) sed_run_time(&runner);
    }
}

static bool save_picture(const char *path)
{
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    fprintf(f, "P4\n200 200\n");
    for (size_t i = 0; i < sizeof shown; i++) fputc(~shown[i] & 0xFF, f);
    return fclose(f) == 0;
}

// Words: f + - s press a button, with :3000 for ms; w:60000 waits; =FILE saves the screen; other keys as in the window.
static int run_script(char *script)
{
    for (char *word = strtok(script, " "); word; word = strtok(NULL, " ")) {
        const char *colon = strchr(word, ':');
        int ms = colon ? atoi(colon + 1) : 80;
        const char *b = strchr("f+-s", word[0]);
        if (word[0] == '=') {
            if (!save_picture(word + 1)) return perror(word + 1), 1;
        } else if (word[0] == 'w' && colon) {
            pass(ms);
        } else if (b) {
            button((int)(b - "f+-s"), true);
            pass(ms);
            button((int)(b - "f+-s"), false);
            pass(50);
        } else {
            key(word[0]);
        }
    }
    return 0;
}

int main(int argc, char **argv)
{
    const char *folder = "sim-data";
    char *script = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--data") == 0 && i + 1 < argc) folder = argv[++i];
        else if (strcmp(argv[i], "--keys") == 0 && i + 1 < argc) script = argv[++i];
        else return fputs(help, stderr), strcmp(argv[i], "--help") != 0;
    }
    scripted = script;
    if (!storage_open(folder)) return perror(folder), 1;
    sed_ui_init(&layout);
    if (scripted) {
        load_clock();
        sed_run_start(&runner, chip.known, false);
        return run_script(script);
    }

    if (SDL_Init(SDL_INIT_VIDEO) != 0) return fprintf(stderr, "SDL: %s\n", SDL_GetError()), 1;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0) {
        SDL_AudioSpec want = {
            .freq = RATE, .format = AUDIO_S16SYS, .channels = 1, .samples = 1024, .callback = fill_audio};
        audio = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    }
    if (!audio) fprintf(stderr, "No sound: %s\n", SDL_GetError());
    window = SDL_CreateWindow("Sedum", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIN_W, WIN_H, 0);
    renderer = window ? SDL_CreateRenderer(window, -1, 0) : NULL;
    if (!renderer) return fprintf(stderr, "SDL: %s\n", SDL_GetError()), 1;
    screen = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SED_WIDTH, SED_HEIGHT);
    fputs(help, stdout);
    load_clock();
    sed_run_start(&runner, chip.known, false);

    bool go_on = true;
    uint64_t looked = 0;
    while (go_on) {
        int64_t wait = is_off || runner.next_wake == SED_NEVER ? 1000 : (runner.next_wake - now()) / chip.speed;
        SDL_Event e;
        if (SDL_WaitEventTimeout(&e, wait < 1 ? 1 : wait > 200 ? 200 : (int)wait)) {
            do go_on = handle(&e) && go_on;
            while (SDL_PollEvent(&e));
        }
        if (!is_off) sed_run_time(&runner);
        if (SDL_GetTicks64() - looked >= 200) { // for changed layout files
            looked = SDL_GetTicks64();
            if (live_faces(FACES_DIR) && !is_off) draw_again();
        }
    }
    live_end();
    store_clock();
    SDL_Quit();
    return 0;
}
