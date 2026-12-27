/* A-Net Arcade -- Hopper on the stage. */
#include "games.h"
#include "hopper.h"
#include "stage.h"
#include "snd.h"
#include "hot.h"
#include <stdio.h>
#include <string.h>
static Hopper H;
static int s_first;
static void start(int d, unsigned seed) { hopper_new(&H, d, seed); s_first = TICKS * 2; }
static void tick(const Input *in)
{
    static const struct { unsigned ev; int sfx; } S[] = { { EV_OVER, SFX_OVER }, { EV_LEVEL, SFX_LEVEL }, { EV_LIFE, SFX_LIFE }, { EV_BONUS, SFX_BONUS }, { EV_HOME, SFX_HOME }, { EV_SQUASH, SFX_SQUASH },
                                                          { EV_SPLASH, SFX_SPLASH }, { EV_FRIEND, SFX_FRIEND }, { EV_HURRY, SFX_HURRY }, { EV_HOP, SFX_HOP } };
    unsigned i;
    if (s_first > 0) s_first--;
    hopper_tick(&H, in);
    for (i = 0; i < sizeof S / sizeof S[0]; i++) if (H.ev & S[i].ev) { snd_sfx(S[i].sfx); break; }
    if (H.ev & EV_LEVEL) s_first = 0;
}
static void hud(void)
{
    int i, w = 24, left = H.time_max ? H.time * w / H.time_max : 0;
    scr_fill(1, 1, 80, 1, ' ', ATTR(WHITE, BLUE)); scr_fill(1, 24, 80, 1, ' ', ATTR(GRAY, BLACK));
    scr_printf(2, 1, ATTR(YELLOW, BLUE), "HOPPER"); scr_printf(12, 1, ATTR(WHITE, BLUE), "Score %07ld", H.score); scr_printf(30, 1, ATTR(WHITE, BLUE), "Level %d", H.level);
    scr_printf(42, 1, ATTR(WHITE, BLUE), "Frogs %d", H.lives);
    if (H.carrying) scr_put(60, 1, "Bring it home!", ATTR(LMAGENTA, BLUE));
    scr_put(2, 24, "Time", ATTR(GRAY, BLACK));
    for (i = 0; i < w; i++) scr_putc(7 + i, 24, i < left ? 0xDB : 0xB0, ATTR(i >= left ? DGRAY : left < w / 4 ? LRED : left < w / 2 ? YELLOW : LGREEN, BLACK));
    scr_put(36, 24, "Arrows or click", ATTR(DGRAY, BLACK)); hot(54, 24, "P pause", 'P', ATTR(GRAY, BLACK)); hot(63, 24, "M sound", 'M', ATTR(GRAY, BLACK)); hot(72, 24, "Q quit", 'Q', ATTR(GRAY, BLACK));
}
static void draw(void)
{
    static const int LOOK[] = { HD_CAR, HD_TAXI, HD_RACER, HD_TRUCK };
    int i, j, x = H.x / 16, y = H.y * HP_LANE_H, f = H.face == IN_UP ? 0 : H.face == IN_RIGHT ? 1 : H.face == IN_DOWN ? 2 : 3;
    for (i = 0; i < HP_HOMES; i++) if (H.home[i]) st_sprite(HD_HOMEFROG, HP_HOME_X(i), 0);
    if (H.fly >= 0) st_sprite(HD_FLY, HP_HOME_X(H.fly), H.tick / 6 % 2);
    if (H.croc >= 0) st_sprite(HD_HOMECROC, HP_HOME_X(H.croc), 0);
    for (i = 1; i < HP_LANES; i++) for (j = 0; j < H.lane[i].n; j++) {
        const HpThing *t = &H.lane[i].t[j];
        int tx = t->x / 16 - t->w, ty = i * HP_LANE_H, id;
        if (tx >= FIELD_W || tx + t->w <= 0) continue;
        switch (t->kind) {
        case HP_LOG: id = HD_LOG + (t->w == 160); break;
        case HP_CROC: id = HD_CROC + (H.tick / 20 % 3 == 0); break;
        case HP_TURTLES: { int u = hopper_under(&H, t); if (u == 2) continue; id = HD_TURTLES + (t->w == 96) * 3 + (u ? 2 : (int)(H.tick / 10 % 2)); break; }
        case HP_CAR: id = HD_CAR + j % 2; break;
        default: id = LOOK[t->kind]; break;
        }
        st_sprite(id, tx, ty);
        if (H.friend_lane == i && H.friend_log == j) st_sprite(HD_FROGLET, tx + t->w / 2 - 16, ty);
    }
    if (H.snake) st_sprite(HD_SNAKE + (H.snake_v < 0) * 2 + (int)(H.tick / 6 % 2), H.snake_x / 16, 5 * HP_LANE_H);
    if (H.state == HP_DYING) {
        int t = TICKS * 3 / 2 - H.wait;
        if (H.how == HP_BY_WATER || H.how == HP_BY_EDGE) { if (t < 18) st_sprite(HD_SPLASH + t / 6, x, y); }
        else st_sprite(HD_SPLAT, x, y);
    } else if (H.state == HP_PLAY) {
        if (H.hop) { x = (H.x * (HP_HOP - H.hop) + H.from_x * H.hop) / HP_HOP / 16; y = (H.y * (HP_HOP - H.hop) + H.from_y * H.hop) * HP_LANE_H / HP_HOP; }
        if (H.carrying) st_sprite(HD_FROGLET, x, y + (f == 0 ? 10 : f == 2 ? -10 : 0));
        st_sprite(HD_FROG + f * 2 + (H.hop > 0), x, y);
    }
    hud();
}
static void over(void)
{
    static const char *const HOW[] = { "Flattened!", "Splash! Frogs in here can't swim.", "No room there!", "Eaten!", "Snake!", "Out of time!" };
    if (H.state == HP_DONE) st_banner(12, "GAME OVER", ATTR(WHITE, RED));
    else if (H.state == HP_DYING) st_banner(12, HOW[H.how], ATTR(YELLOW, RED));
    else if (H.state == HP_CLEARED) st_banner(12, "ALL FIVE HOME!", ATTR(WHITE, GREEN));
    else if (s_first) st_banner(12, "GET READY", ATTR(WHITE, BLUE));
}
static void click(Input *in)                    /* hop toward it */
{
    int dx = in->mx - (H.x / 16 + HP_FROG / 2), dy = in->my - (H.y * HP_LANE_H + HP_LANE_H / 2);
    if (dx > -HP_FROG / 2 && dx < HP_FROG / 2 && dy > -HP_LANE_H / 2 && dy < HP_LANE_H / 2) dy = -HP_LANE_H;      /* on the frog: ahead */
    in->go = dy <= -HP_LANE_H / 2 && -dy >= (dx < 0 ? -dx : dx) ? IN_UP : dy >= HP_LANE_H / 2 && dy >= (dx < 0 ? -dx : dx) ? IN_DOWN : dx < 0 ? IN_LEFT : IN_RIGHT;
}
static int done(void) { return H.state == HP_DONE; }
static long score(void) { return H.score; }
static const char *const HELP[] = {
    "Get five frogs across the road and the river, into the five homes.", "",
    "Road: keep clear of everything. Orange racers are fast.",
    "River: ride the logs and turtles. The water is deadly.",
    "Turtles that shrink are about to dive. Be somewhere else.",
    "A crocodile's back is safe. Its mouth isn't.", "",
    "New ground 10    Home 50 + time left    All five home 1000",
    "A fly in a home 200    A lost froglet brought home 200",
    "Medium pays double, Hard pays triple. A new frog every 20,000.", "",
    "Arrows, W A S D, 8 4 6 2, a gamepad, or click where to hop.", NULL };
const Game GAME_HOPPER = { PIC_HOPPER, MUS_HOPPER, 6, 1, 0, HELP, start, tick, draw, over, done, score, click, NULL, &H, sizeof H };
