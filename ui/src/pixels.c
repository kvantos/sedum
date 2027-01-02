// Smooth lines without gray (research R1 of feature 002): both edges of a line step at the same rows, and every angle
// is worked out in one eighth of the circle and mirrored.
#include "pixels.h"

#include "draw.h"
#include "sedum/calendar.h"

static uint8_t *pixels;

void px_begin(uint8_t *picture) { pixels = picture; }

void px_dot(int x, int y, bool black)
{
    if (!pixels || x < 0 || y < 0 || x >= SED_WIDTH || y >= SED_HEIGHT) return;
    uint8_t bit = (uint8_t)(0x80 >> (x % 8));
    uint8_t *p = &pixels[y * (SED_WIDTH / 8) + x / 8];
    *p = (uint8_t)(black ? *p & ~bit : *p | bit);
}

int32_t px_sine(int angle)
{
    int a = (angle % TURN + TURN) % TURN;
    int32_t low = lv_trigo_sin((int16_t)(a / 4)), high = lv_trigo_sin((int16_t)(a / 4 + 1));
    return low + (high - low) * (a % 4) / 4;
}

int px_along_x(int angle, int radius) { return (int)(px_sine(angle) * radius * 16 / 32768); }
int px_along_y(int angle, int radius) { return (int)(-px_sine(angle + TURN / 4) * radius * 16 / 32768); }

static int down(int64_t a, int64_t b) { return (int)sed_floor_div(a, b); }
static int nearest(int64_t a, int64_t b) { return down(2 * a + b, 2 * b); }

// In the first eighth v goes along the line and u to its side.
static void dot_in_eighth(int cx, int cy, int u, int v, int quarter, bool mirrored, bool black)
{
    int x = mirrored ? v : u, y = mirrored ? -u : -v;
    for (int i = 0; i < quarter; i++) {
        int was = x;
        x = -y;
        y = was;
    }
    px_dot(cx + x, cy + y, black);
}

void px_ray(int cx, int cy, const px_ray_shape *r)
{
    int a = (r->angle % TURN + TURN) % TURN, quarter = a / (TURN / 4);
    a %= TURN / 4;
    bool mirrored = a + quarter % 2 > TURN / 8; // 45 degrees itself is mirrored in every other quarter
    if (mirrored) a = TURN / 4 - a;
    const int64_t sin = px_sine(a), cos = px_sine(TURN / 4 - a);
    // The far end lies on a dot, so that the steps in between are as even as they can be.
    const int end_v = nearest(r->to * cos, 32768), end_u = nearest(r->to * sin, 32768);
    if (end_v <= 0) return;
    const int beyond = r->flat ? 0 : r->width2;
    for (int v = nearest(r->from * cos, 32768) - beyond; v <= end_v + beyond; v++) {
        int middle = down((int64_t)v * end_u * 16, end_v); // in 1/16 dot, like everything below
        int distance = down(v * 16 * cos + middle * sin, 32768);
        int part = LV_MIN(LV_ABS(distance), r->to * 16);
        int width = r->width2 * 8 + (r->tip2 - r->width2) * 8 * part / (r->to * 16);
        int across = (int)(width * 32768 / cos); // along the row
        int first, last;
        if (r->width2 == r->tip2) {
            int dots = LV_MAX(1, nearest(across, 16));
            first = down(middle - (dots - 1) * 8 + 8, 16);
            last = first + dots - 1;
        } else {
            first = -down(across / 2 - middle, 16);
            last = LV_MAX(first, down(middle + across / 2, 16));
        }
        for (int u = first; u <= last; u++) {
            int d = down((v * cos + u * sin) * 16, 32768);
            if (r->flat || (d >= r->from * 16 - 8 && d <= r->to * 16 + 8))
                dot_in_eighth(cx, cy, u, v, quarter, mirrored, r->black);
        }
    }
}

void px_disc(int cx, int cy, int radius, bool black)
{
    for (int y = -radius; y <= radius; y++)
        for (int x = -radius; x <= radius; x++)
            if (x * x + y * y <= radius * radius + radius) px_dot(cx + x, cy + y, black); // no single dots at the sides
}

void px_box(int x, int y, int right, int bottom, int round)
{
    for (int i = x + round; i <= right - round; i++) px_dot(i, y, true), px_dot(i, bottom, true);
    for (int i = y + round; i <= bottom - round; i++) px_dot(x, i, true), px_dot(right, i, true);
    for (int k = 1; k < round; k++) {
        px_dot(x + k, y + round - k, true), px_dot(right - k, y + round - k, true);
        px_dot(x + k, bottom - round + k, true), px_dot(right - k, bottom - round + k, true);
    }
}

void px_line(int x1, int y1, int x2, int y2, int width, bool black)
{
    int dx = x2 - x1, dy = y2 - y1;
    bool steep = LV_ABS(dy) > LV_ABS(dx);
    int long_way = steep ? dy : dx, side_way = steep ? dx : dy, steps = LV_ABS(long_way);
    for (int i = 0; i <= steps; i++) {
        int along = long_way < 0 ? -i : i, aside = steps ? nearest((int64_t)i * side_way, steps) : 0;
        for (int k = 0; k < width; k++) {
            int across = aside + k - (width - 1) / 2;
            px_dot(x1 + (steep ? across : along), y1 + (steep ? along : across), black);
        }
    }
}

uint32_t px_next_character(const char *text, uint32_t *i)
{
    unsigned char b = (unsigned char)text[(*i)++];
    int more = b < 0x80 ? 0 : b < 0xE0 ? 1 : b < 0xF0 ? 2 : 3;
    uint32_t c = more ? b & (0x3Fu >> more) : b;
    for (; more && text[*i]; more--) c = c << 6 | ((unsigned char)text[(*i)++] & 0x3F);
    return c;
}

// Our fonts hold one bit per dot, one row after the other without gaps.
void px_text(int x, int y, const lv_font_t *font, const char *text, bool black)
{
    const lv_font_fmt_txt_dsc_t *dsc = font->dsc;
    for (uint32_t i = 0; text[i];) {
        uint32_t c = px_next_character(text, &i);
        lv_font_glyph_dsc_t g;
        if (!lv_font_get_glyph_dsc(font, &g, c, 0)) continue;
        const uint8_t *bits = dsc->glyph_bitmap + dsc->glyph_dsc[g.gid.index].bitmap_index;
        int left = x + g.ofs_x, top = y + font->line_height - font->base_line - g.box_h - g.ofs_y;
        for (int k = 0; k < g.box_w * g.box_h; k++)
            if (bits[k / 8] & 0x80 >> k % 8) px_dot(left + k % g.box_w, top + k / g.box_w, black);
        x += g.adv_w;
    }
}
