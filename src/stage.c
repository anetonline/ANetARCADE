/* A-Net Arcade -- the stage.  See stage.h.
 *
 * HD: image buffer 1 holds the sprites (caps.c), buffer 0 the still picture.
 * A frame is the picture pasted back and every sprite pasted over it, all in
 * one synchronized update, so nothing flickers.  A sprite's paste is a
 * terminal macro holding the command up to its place: about 20 bytes each. */
#include "stage.h"
#include "caps.h"
#include "game.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#define APC "\x1b_SyncTERM:"
#define ST  "\x1b\\"
#define TOP 2                                /* the text row the field starts at */
#define PW 80
#define PH (FIELD_H / 8)

static int  s_picture, s_hd, s_fresh, s_holes[25];
static char s_frame[60000], s_last[60000];
static size_t s_len;
static signed char s_macro[HD_COUNT];
static int  s_macros;
static Color s_px[PH][PW], s_bg[PH][PW];

/* A macro holds the first part of a command, and the rest follows it as text.
 * SyncTERM joins the two; RGTerm runs the macro by itself and would print the
 * rest on the screen.  So only SyncTERM gets macros, and for the others the
 * first part is kept here and sent each time. */
static char s_body[64][256];
static void spell_out(char *b, size_t n)
{
    char rest[256];
    int m = 0, at = 0;
    if (caps_macros() || sscanf(b, "\x1b[%d*z%n", &m, &at) != 1 || !at || m < 0 || m > 63) return;
    snprintf(rest, sizeof rest, "%s", b + at);
    snprintf(b, n, "%s%s", s_body[m], rest);
}
static void out(const char *fmt, ...)
{
    char b[520];
    int n;
    va_list ap;
    va_start(ap, fmt); n = vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    if (n > 0 && (size_t)n < sizeof b) { spell_out(b, sizeof b); n = (int)strlen(b); }
    if (n > 0 && (size_t)n < sizeof b && s_len + (size_t)n < sizeof s_frame) { memcpy(s_frame + s_len, b, (size_t)n + 1); s_len += (size_t)n; }
}
static void define_macro(int n, const char *body)
{
    if (!caps_macros()) { if (n >= 0 && n < 64) snprintf(s_body[n], sizeof s_body[n], "%s", body); return; }
    {
    char b[360];
    int o = snprintf(b, sizeof b, "\x1bP%d;0;1!z", n);
    for (; *body && o < (int)sizeof b - 4; body++) o += snprintf(b + o, sizeof b - (size_t)o, "%02x", (unsigned char)*body);
    snprintf(b + o, sizeof b - (size_t)o, ST);
    out("%s", b);
    }
}

/* ------------------------------------------------------------------ */
/*  Half blocks                                                        */
/* ------------------------------------------------------------------ */
/* The nearest of 256 colors, but keeping the hue: plain nearest turns every
 * dark brown and green gray. */
static Color shade(Color c)
{
    static short memo[4096];                 /* by 4 bits of each; 0: not worked out yet */
    static const unsigned char L[6] = { 0, 95, 135, 175, 215, 255 };
    int r = TC_R(c), g = TC_G(c), b = TC_B(c), k = (r >> 4) << 8 | (g >> 4) << 4 | b >> 4, i, best = 16;
    long least = 1L << 30;
    if (term_24bit()) return c;
    for (i = 0; i < TWINS; i++) if (g_twin[i].rgb == c) return term_256() ? g_twin[i].x256 : g_twin[i].dos;
    if (memo[k]) return (Color)memo[k];
    r = (r & 0xF0) + 8; g = (g & 0xF0) + 8; b = (b & 0xF0) + 8;
    for (i = 16; i < 256; i++) {
        int R = i < 232 ? L[(i - 16) / 36] : 8 + (i - 232) * 10, G = i < 232 ? L[(i - 16) / 6 % 6] : R, B = i < 232 ? L[(i - 16) % 6] : R;
        int y = (r * 3 + g * 6 + b) / 10 - (R * 3 + G * 6 + B) / 10, u = (r - g) - (R - G), v = (g - b) - (G - B);
        long d = 2L * y * y + 2L * u * u + 2L * v * v;
        if (r - g > 14 && g - b > 14 && (R <= G || G <= B)) d += 40L * (r - b) * (r - b) / 4;
        if (d < least && i != 255) { least = d; best = i; }
    }
    memo[k] = (short)best;
    return (Color)best;
}
static void half_blocks(int row, int rows)
{
    int x, y;
    for (y = 0; y < rows; y++) for (x = 0; x < PW; x++) scr_putc2(x + 1, row + y, 0xDF, shade(s_px[y * 2][x]), shade(s_px[y * 2 + 1][x]));
}
static const unsigned *still_px(int id) { return term_24bit() ? g_lo_picture[id].px : g_lo_picture[id].flat; }
static int down8(int v) { return v >= 0 ? (v + 4) / 8 : -((-v + 3) / 8); }

/* ------------------------------------------------------------------ */
/*  The stage                                                          */
/* ------------------------------------------------------------------ */
void st_open(int picture)
{
    s_picture = picture;
    s_hd = caps_hd_on() && caps_picture_ready(picture);
    scr_clear(ATTR(GRAY, BLACK)); scr_invalidate();
    s_fresh = 1; s_last[0] = 0; memset(s_holes, 0, sizeof s_holes);
    memcpy(s_bg, still_px(picture), sizeof s_bg);
}
void st_picture(int picture)
{
    s_picture = picture; s_hd = caps_hd_on() && caps_picture_ready(picture); s_fresh = 1; s_last[0] = 0;
    memcpy(s_bg, still_px(picture), sizeof s_bg);
    st_begin();
}
void st_stamp(int id, int x, int y)
{
    st_sprite(id, x, y);
}
void st_stamped(void)
{
    if (!s_hd) memcpy(s_bg, s_px, sizeof s_bg);
    else out(APC "P;Copy;B=0;X=0;Y=%d;W=%d;H=%d" ST, g_hds->ch, 80 * g_hds->cw, FIELD_H / 16 * g_hds->ch);
}
void st_begin(void)
{
    int y;
    s_len = 0; s_frame[0] = 0;
    if (!s_hd) { memcpy(s_px, s_bg, sizeof s_px); return; }
    if (s_fresh) {
        memset(s_macro, 0, sizeof s_macro);
        scr_hole(1, TOP, SCR_W, FIELD_H / 16);
        caps_draw_picture(s_picture, TOP, FIELD_H / 16);
        { char b[80]; snprintf(b, sizeof b, APC "P;Copy;B=0;X=0;Y=%d;W=%d;H=%d" ST, g_hds->ch, 80 * g_hds->cw, FIELD_H / 16 * g_hds->ch); scr_pre(b); }
        { char b[100]; snprintf(b, sizeof b, APC "P;Paste;B=0;SX=0;SY=0;SW=%d;SH=%d;DX=0;DY=%d" ST, 80 * g_hds->cw, FIELD_H / 16 * g_hds->ch, g_hds->ch); define_macro(0, b); }
        s_macros = 1; s_fresh = 0;
    }
    for (y = 0; y < 25; y++) if (s_holes[y]) { scr_hole(1, y, SCR_W, 1); s_holes[y] = 0; s_last[0] = 0; }      /* last frame's banner goes */
    out("\x1b[0*z");
}
void st_sprite(int id, int x, int y)
{
    if (id < 0 || id >= HD_COUNT) return;
    if (!s_hd) {
        const LoArt *a = &g_lo[id];
        int i, j, X = down8(x), Y = down8(y);
        for (j = 0; j < a->h; j++) for (i = 0; i < a->w; i++) {
            unsigned c = a->px[j * a->w + i];
            if (c && X + i >= 0 && X + i < PW && Y + j >= 0 && Y + j < PH) s_px[Y + j][X + i] = c;
        }
    } else {
        const HdRect *r = &g_hds->rect[id];
        int fw = 80 * g_hds->cw, fh = FIELD_H / 16 * g_hds->ch, w = r->w, h = r->h, sx = 0, sy = 0;
        x = x * g_hds->cw / 8; y = y * g_hds->ch / 16;
        if (x < 0) { sx = -x; w -= sx; x = 0; }
        if (y < 0) { sy = -y; h -= sy; y = 0; }
        if (x + w > fw) w = fw - x;
        if (y + h > fh) h = fh - y;
        if (w <= 0 || h <= 0) return;
        y += g_hds->ch;
        if (w == r->w && h == r->h) {
            if (!s_macro[id] && s_macros < 64) {
                char b[200];
                snprintf(b, sizeof b, APC "P;Paste;B=1;MBUF;SX=%d;SY=%d;SW=%d;SH=%d;MX=%d;MY=%d;DX=", r->x, r->y, w, h, r->x, r->y);
                define_macro(s_macros, b); s_macro[id] = (signed char)s_macros++;
            }
            if (s_macro[id]) { out("\x1b[%d*z%d;DY=%d" ST, s_macro[id], x, y); return; }
        }
        out(APC "P;Paste;B=1;MBUF;SX=%d;SY=%d;SW=%d;SH=%d;MX=%d;MY=%d;DX=%d;DY=%d" ST, r->x + sx, r->y + sy, w, h, r->x + sx, r->y + sy, x, y);
    }
}
void st_end(void)
{
    if (!s_hd) { half_blocks(TOP, FIELD_H / 16); return; }
    if (strcmp(s_frame, s_last)) { scr_pre(s_frame); memcpy(s_last, s_frame, s_len + 1); }
}
/* after st_end(): text goes over the picture */
void st_banner(int row, const char *text, uint8_t attr)
{
    int n = (int)strlen(text) + 4, x = (SCR_W - n) / 2 + 1;
    if (s_hd && row >= 0 && row < 25) {
        /* SyncTERM doesn't draw a character again that it has there already, even
         * with a picture pasted over it: the colors change a hair every time */
        static const unsigned char EGA[16][3] = { { 0, 0, 0 }, { 0, 0, 168 }, { 0, 168, 0 }, { 0, 168, 168 }, { 168, 0, 0 }, { 168, 0, 168 }, { 168, 84, 0 }, { 168, 168, 168 },
                                                  { 84, 84, 84 }, { 84, 84, 255 }, { 84, 255, 84 }, { 84, 255, 255 }, { 255, 84, 84 }, { 255, 84, 255 }, { 255, 255, 84 }, { 255, 255, 255 } };
        static int hair;
        const unsigned char *f = EGA[attr & 15], *b = EGA[attr >> 4 & 7];
        int i, len = n - 4;
        hair ^= 1;
        scr_hole(x, row, n, 1); s_holes[row] = 1;
        for (i = 0; i < n; i++) scr_putc2(x + i, row, i >= 2 && i < len + 2 ? (unsigned char)text[i - 2] : ' ', TC_RGB(f[0], f[1], f[2]), TC_RGB(b[0], b[1] + hair, b[2]));
        return;
    }
    scr_fill(x, row, n, 1, ' ', attr);
    scr_put(x + 2, row, text, attr);
}
static char s_back[100];
void st_again(void) { scr_pre(s_back); }
void st_still(int picture, int rows)
{
    scr_clear(ATTR(GRAY, BLACK));
    if (caps_hd_on()) scr_invalidate();                     /* a picture may be on the screen; without one, only what changed is sent */
    if (caps_hd_on() && caps_picture_ready(picture)) {
        scr_clear(ATTR(GRAY, BLACK)); scr_invalidate(); scr_hole(1, 1, SCR_W, rows); caps_draw_picture(picture, 1, rows);
        snprintf(s_back, sizeof s_back, APC "P;Paste;B=0;SX=0;SY=0;SW=%d;SH=%d;DX=0;DY=0" ST, 80 * g_hds->cw, rows * g_hds->ch);
        { char b[80]; snprintf(b, sizeof b, APC "P;Copy;B=0;X=0;Y=0;W=%d;H=%d" ST, 80 * g_hds->cw, rows * g_hds->ch); scr_pre(b); }
        return;
    }
    { const LoArt *a = &g_lo_picture[picture]; const unsigned *px = still_px(picture); int x, y; for (y = 0; y < rows && y * 2 + 1 < a->h; y++) for (x = 0; x < PW; x++) scr_putc2(x + 1, y + 1, 0xDF, shade(px[y * 2 * PW + x]), shade(px[(y * 2 + 1) * PW + x])); }
}
