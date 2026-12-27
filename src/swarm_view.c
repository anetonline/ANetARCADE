/* A-Net Arcade -- Star Swarm on the stage. */
#include "games.h"
#include "swarm.h"
#include "stage.h"
#include "snd.h"
#include "hot.h"
#include <math.h>
#include <stdio.h>
static Swarm S;
static void start(int d, unsigned seed) { swarm_new(&S, d, seed); }
static void tick(const Input *in)
{
    static const struct { unsigned ev; int sfx; } T[] = { { EV_OVER, SFX_OVER }, { EV_CRASH, SFX_CRASH }, { EV_LIFE, SFX_LIFE }, { EV_BONUS, SFX_BONUS }, { EV_LEVEL, SFX_LEVEL }, { EV_READY, SFX_READY }, { EV_CATCH, SFX_CATCH } };
    unsigned i;
    swarm_tick(&S, in);
    for (i = 0; i < sizeof T / sizeof T[0]; i++) if (S.ev & T[i].ev) { snd_sfx(T[i].sfx); return; }
    if (S.ev & EV_POP) snd_sfx(SFX_POP);
    else if (S.ev & EV_DENT) snd_sfx(SFX_DENT);
    if (S.ev & EV_DIVE) snd_sfx(SFX_DIVE);
    if (S.ev & EV_SHOT) snd_sfx(SFX_SHOT);
}
static void hud(void)
{
    int x = 2;
    scr_fill(1, 1, 80, 1, ' ', ATTR(WHITE, BLUE)); scr_fill(1, 24, 80, 1, ' ', ATTR(GRAY, BLACK));
    scr_put(2, 1, "STAR SWARM", ATTR(YELLOW, BLUE)); scr_printf(15, 1, ATTR(WHITE, BLUE), "Score %07ld", S.score); scr_printf(32, 1, ATTR(WHITE, BLUE), "Wave %d", S.wave); scr_printf(42, 1, ATTR(WHITE, BLUE), "Ships %d", S.lives);
    if (S.bonus) scr_printf(54, 1, ATTR(LCYAN, BLUE), "BONUS WAVE  %d of %d", S.hits, SW_MAX);
    if (S.twin) { scr_put(x, 24, "Wingman", ATTR(LBLUE, BLACK)); x += 9; }
    if (S.shield) { scr_put(x, 24, "Shield", ATTR(LCYAN, BLACK)); x += 8; }
    if (S.rapid) scr_printf(x, 24, ATTR(YELLOW, BLACK), "Rapid %d", (S.rapid + TICKS - 1) / TICKS);
    scr_put(29, 24, "Left/Right  Space fires", ATTR(DGRAY, BLACK)); hot(54, 24, "P pause", 'P', ATTR(GRAY, BLACK)); hot(63, 24, "M sound", 'M', ATTR(GRAY, BLACK)); hot(72, 24, "Q quit", 'Q', ATTR(GRAY, BLACK));
}
static void draw(void)
{
    static const int KIND[] = { HD_DRONE, HD_WASP, HD_CHIEF };
    int i, x = (int)S.x;
    for (i = 0; i < 14; i++) {                              /* the stars go by */
        int fast = i % 3 == 0;
        st_sprite(HD_STAR + fast, (i * 197 + 31) % 632, (int)((S.tick * (fast ? 4 : 2) + i * 83) % 360) - 8);
    }
    for (i = 0; i < SW_MAX; i++) if (S.foe[i].state >= SW_ENTER) {
        const SwFoe *f = &S.foe[i];
        int id = f->kind == SW_CHIEF && f->hp < 2 && !S.bonus ? HD_DENTED : KIND[f->kind];
        if (f->state == SW_SIT) id += (int)(S.tick / 14 % 2);
        else id += 2 + ((int)floorf(f->a / 0.785398f + 0.5f) & 7);
        st_sprite(id, (int)f->x - 16, (int)f->y - 16);
    }
    if (S.cap.on) st_sprite(HD_CAPSULE + S.cap_kind, (int)S.cap.x - 16, (int)S.cap.y - 12);
    for (i = 0; i < SW_SHOTS; i++) if (S.shot[i].on) st_sprite(HD_BOLT, (int)S.shot[i].x - 4, (int)S.shot[i].y - 8);
    if (S.state != SW_DOWN && S.state != SW_DONE && (!S.safe || S.tick / 3 % 2)) {
        int two = S.twin ? 16 : 0;
        for (i = -1; i <= 1; i += 2) {
            st_sprite(HD_SHIP, x + i * two - 16, SW_SHIP_Y - 16);
            st_sprite(HD_FLAME + (int)(S.tick / 3 % 2), x + i * two - 8, SW_SHIP_Y + 13);
            if (!two) break;
        }
        if (S.shield) st_sprite(HD_BUBBLE, x - 24, SW_SHIP_Y - 23);
    }
    for (i = 0; i < SW_BOMBS; i++) if (S.bomb[i].on) st_sprite(HD_BOMB, (int)S.bomb[i].x - 4, (int)S.bomb[i].y - 8);
    for (i = 0; i < SW_MAX; i++) if (S.foe[i].boom) { int k = (12 - S.foe[i].boom) * 5 / 12; st_sprite(HD_POP + k, (int)S.foe[i].x - 24, (int)S.foe[i].y - 24); }
    if (S.state == SW_DOWN && S.wait > TICKS) { int k = (TICKS * 2 - S.wait) / 4; st_sprite(HD_POP + (k > 4 ? 4 : k), x - 24, SW_SHIP_Y - 24); st_sprite(HD_POP + (k > 3 ? 3 : k), x - 24 + (k % 2 ? 16 : -16), SW_SHIP_Y - 30); }
    hud();
}
static void over(void)
{
    char b[60];
    if (S.state == SW_DONE) st_banner(12, "GAME OVER", ATTR(WHITE, RED));
    else if (S.state == SW_READY) { snprintf(b, sizeof b, S.bonus ? "WAVE %d: BONUS! They don't shoot. Get them all." : "WAVE %d", S.wave); st_banner(14, b, ATTR(WHITE, S.bonus ? MAGENTA : BLUE)); }
    else if (S.state == SW_CLEAR && S.bonus) { snprintf(b, sizeof b, S.perfect ? "PERFECT! ALL %d - 10,000 BONUS" : "YOU GOT %d OF 40", S.last_hits); st_banner(12, b, ATTR(WHITE, MAGENTA)); }
    else if (S.state == SW_CLEAR) st_banner(12, "WAVE CLEARED", ATTR(WHITE, GREEN));
}
static int done(void) { return S.state == SW_DONE; }
static long score(void) { return S.score; }
static const char *const HELP[] = {
    "Squadrons fly in, form up, and dive at you. Clear them all.", "",
    "Drone 50    Wasp 80    Chief 150, takes two hits",
    "Double or more in flight. A diving chief is worth 400.",
    "A chief hit in a dive drops a capsule. Catch it:",
    "   blue: a wingman, twice the guns    green: a shield",
    "   orange: rapid fire for 12 seconds", "",
    "Every fourth wave is a bonus wave: get all 40 for 10,000.",
    "Medium pays double, Hard pays triple. A new ship at 20,000,",
    "then every 40,000.", "",
    "Left/Right or A D, Space fires. The mouse flies the ship, its",
    "button fires. If the ship keeps going by itself, Down stops it.", NULL };
const Game GAME_SWARM = { PIC_SWARM, MUS_SWARM, 0, 2, IN_LEFT | IN_RIGHT, HELP, start, tick, draw, over, done, score, NULL, NULL, &S, sizeof S };
