/* A-Net Arcade -- Turtle Bridge on the stage. */
#include "games.h"
#include "bridge.h"
#include "stage.h"
#include "snd.h"
#include "hot.h"
#include <stdio.h>
static Bridge B;
static int s_sold_wait, s_steal_wait;
static void start(int d, unsigned seed) { bridge_new(&B, d, seed); s_sold_wait = s_steal_wait = 0; }
static void tick(const Input *in)
{
    static const struct { unsigned ev; int sfx; } T[] = { { BE_LIFE, SFX_LIFE }, { BE_LEVEL, SFX_LEVEL }, { BE_READY, SFX_READY }, { BE_SOLD, SFX_HOME }, { BE_HURRY, SFX_HURRY }, { BE_SPLASH, SFX_SPLASH }, { BE_STOLEN, SFX_SQUAWK }, { BE_BIRD, SFX_SQUAWK },
                                                          { BE_FRUIT, SFX_CATCH }, { BE_PACK, SFX_PACK }, { BE_LONG, SFX_BOING }, { BE_HOP, SFX_HOP }, { BE_LOOK, SFX_BUBBLE } };
    unsigned i;
    bridge_tick(&B, in);
    if (s_sold_wait) s_sold_wait--;
    if (s_steal_wait) s_steal_wait--;
    if (B.ev & BE_SOLD) s_sold_wait = TICKS;
    if (B.ev & BE_STOLEN) s_steal_wait = TICKS;
    if (B.ev & BE_BONK) snd_sfx(SFX_KNOCK);
    if (B.ev & BE_OVER) { snd_sfx(B.state == BR_DONE ? SFX_OVER : SFX_MISS); return; }
    for (i = 0; i < sizeof T / sizeof T[0]; i++) if (B.ev & T[i].ev) { snd_sfx(T[i].sfx); return; }
}
static void hud(void)
{
    int i, w = 24, left = B.time_max ? B.time * w / B.time_max : 0;
    if (left > w) left = w;
    scr_fill(1, 1, 80, 1, ' ', ATTR(WHITE, BLUE)); scr_fill(1, 24, 80, 1, ' ', ATTR(GRAY, BLACK));
    scr_put(2, 1, "TURTLE BRIDGE", ATTR(YELLOW, BLUE)); scr_printf(18, 1, ATTR(WHITE, BLUE), "Score %07ld", B.score); scr_printf(35, 1, ATTR(WHITE, BLUE), "Level %d", B.level); scr_printf(46, 1, ATTR(WHITE, BLUE), "Lives %d", B.lives);
    if (B.bonus) scr_printf(58, 1, ATTR(LCYAN, BLUE), "FRUIT ROUND  %d", B.fruit);
    else scr_printf(58, 1, ATTR(LCYAN, BLUE), "Parcels %d of %d", B.sold > B.need ? B.need : B.sold, B.need);
    scr_put(2, 24, B.bonus ? "Time" : "Boat", ATTR(GRAY, BLACK));
    for (i = 0; i < w; i++) scr_putc(7 + i, 24, i < left ? 0xDB : 0xB0, ATTR(i >= left ? DGRAY : left < w / 5 ? LRED : left < w / 2 ? YELLOW : LGREEN, BLACK));
    hot(54, 24, "P pause", 'P', ATTR(GRAY, BLACK)); hot(63, 24, "M sound", 'M', ATTR(GRAY, BLACK)); hot(72, 24, "Q quit", 'Q', ATTR(GRAY, BLACK));
}
static void draw(void)
{
    int i, x = BR_X(B.spot), y = BR_FEET - 48, pose = 0, left = B.face < 0;
    st_sprite(HD_TOURIST + (int)(B.tick / 10 % 2), BR_X(6) + 4, BR_FEET - 46);
    for (i = 0; i < BR_FISH; i++) if (B.fish[i].on) st_sprite(HD_FISH + (B.fish[i].v < 0) * 2 + (int)(B.tick / 5 % 2), (int)B.fish[i].x - 16, (int)B.fish[i].y - 8);
    for (i = 1; i < BR_SPOTS - 1; i++) {
        const BrTurtle *t = &B.turtle[i];
        int X = BR_X(i) - 40;
        if (t->state == BT_UNDER) st_sprite(HD_RIPPLE + (int)(B.tick / 8 % 2), X, BR_FEET + 6);
        else st_sprite(HD_TURTLE + (t->state == BT_UP ? (int)((B.tick / 12 + i) % 2) : t->state == BT_RISE ? 3 : t->left < 8 ? 3 : 2), X, BR_FEET - 6 + (t->state == BT_LOOK && t->left >= 8 ? (int)(B.tick / 3 % 2) * 2 : 0));
    }
    for (i = 0; i < BR_DROPS; i++) if (B.drop[i].on) {
        const BrDrop *d = &B.drop[i];
        if (d->warn > 0 && d->kind == BD_COCONUT) st_sprite(HD_LEAF, BR_X(d->spot) - 16 + (int)(B.tick / 2 % 2) * 4 - 2, 26);
        else st_sprite(HD_DROP + d->kind, BR_X(d->spot) - 8, (int)d->y - 8);
    }
    if (B.state == BR_FALLING) {
        int t = TICKS * 3 / 2 - B.wait;
        if (t < 8) st_sprite(HD_PORTER + left * 4 + 3, x - 16, y + t * 5);
        if (t >= 6 && t < 24) st_sprite(HD_SPLASH + (t - 6) / 6, x - 16, BR_FEET - 6);
    } else if (B.state != BR_DONE) {
        if (B.hop) { int n = B.hop, m = B.hop_max, r = m > 10 ? 44 : 24; x += (BR_X(B.from) - x) * n / m; y -= 4 * r * n * (m - n) / (m * m); pose = 1; }
        else if (B.duck) pose = 2;
        if (!B.safe || B.tick / 3 % 2 || B.state == BR_READY) {
            st_sprite(HD_PORTER + left * 4 + pose, x - 16, y);
            for (i = 0; i < B.packs; i++) st_sprite(HD_PARCEL + i, x - 12, y - 10 - i * 14 + (pose == 2 ? 14 : 0));
        }
    }
    if (B.bird) { int f = B.bird_v < 0; st_sprite(HD_PELICAN + f * 2 + (int)(B.tick / 5 % 2), (int)B.bird_x - 32, BR_FEET - 66); if (B.bird_pack) st_sprite(HD_PARCEL, (int)B.bird_x - 12 + (f ? -18 : 18), BR_FEET - 46); }
    hud();
}
static void over(void)
{
    char b[80];
    if (B.state == BR_DONE) st_banner(12, "GAME OVER", ATTR(WHITE, RED));
    else if (B.state == BR_READY) {
        if (B.bonus) snprintf(b, sizeof b, "LEVEL %d: FRUIT ROUND! Catch all you can.", B.level); else snprintf(b, sizeof b, "LEVEL %d: %d parcels before the boat leaves", B.level, B.need);
        st_banner(10, b, ATTR(WHITE, B.bonus ? MAGENTA : BLUE));
        if (B.level == 2) st_banner(12, "Mind the pelican! Down to duck.", ATTR(YELLOW, BLUE));
        if (B.level == 3) st_banner(12, "Leaves shaking? A coconut is coming.", ATTR(YELLOW, BLUE));
    }
    else if (B.state == BR_CLEAR) { if (B.bonus) snprintf(b, sizeof b, "%d PIECES OF FRUIT!", B.fruit); else snprintf(b, sizeof b, "ALL DELIVERED!"); st_banner(10, b, ATTR(WHITE, GREEN)); }
    else if (s_sold_wait) { snprintf(b, sizeof b, "+%d", B.last_sale * (B.diff + 1)); st_banner(8, b, ATTR(YELLOW, GREEN)); }
    else if (s_steal_wait) st_banner(8, "Stop, thief!", ATTR(WHITE, RED));
}
static int done(void) { return B.state == BR_DONE; }
static long score(void) { return B.score; }
static const char *const HELP[] = {
    "Carry the parcels over the river to the tourist, on the backs",
    "of the turtles, before the boat leaves.", "",
    "A turtle that sees a fish under it looks down, then goes after",
    "it. Don't be there.", "",
    "Wait at your hut to pick up more parcels, up to three. One pays",
    "100, two 250, three 450, times the level. A load slows you down.",
    "The pelican steals parcels: duck. Coconuts fall where the leaves",
    "shake: move. Every fourth level is a fruit round.",
    "Medium pays double, Hard triple. A new life at 15,000, then",
    "every 40,000.", "",
    "Left/Right hop, Up or Space leaps over one turtle, Down ducks.",
    "Or click where to go, and on yourself to duck.", NULL };
const Game GAME_BRIDGE = { PIC_BRIDGE, MUS_BRIDGE, 0, 1, 0, HELP, start, tick, draw, over, done, score, NULL, NULL, &B, sizeof B };
