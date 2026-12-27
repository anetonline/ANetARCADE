/* A-Net Arcade -- Manhole on the stage. */
#include "games.h"
#include "manhole.h"
#include "stage.h"
#include "snd.h"
#include "hot.h"
#include <stdio.h>
static Manhole M;
static int s_note, s_note_wait;
static void start(int d, unsigned seed) { manhole_new(&M, d, seed); s_note_wait = 0; }
static void tick(const Input *in)
{
    static const struct { unsigned ev; int sfx, note; } T[] = { { ME_OVER, SFX_OVER, 0 }, { ME_FALL, SFX_SPLASH, 0 }, { ME_LIFE, SFX_LIFE, 0 }, { ME_PERFECT, SFX_BONUS, 0 }, { ME_LEVEL, SFX_LEVEL, 0 }, { ME_READY, SFX_READY, 0 }, { ME_THIEF, SFX_SPLASH, 1 }, { ME_ROBBED, SFX_MISS, 2 },
                                                                { ME_PLANKS, SFX_CATCH, 3 }, { ME_MAYOR, SFX_BONUS, 4 }, { ME_PLANKS_OUT, SFX_HURRY, 0 }, { ME_CLANK, SFX_CLANK, 0 }, { ME_SAFE, SFX_FRIEND, 0 }, { ME_MOVE, SFX_HOP, 0 } };
    unsigned i;
    manhole_tick(&M, in);
    if (s_note_wait) s_note_wait--;
    for (i = 0; i < sizeof T / sizeof T[0]; i++) if (M.ev & T[i].ev && T[i].note) { s_note = T[i].note; s_note_wait = TICKS * 3 / 2; }
    for (i = 0; i < sizeof T / sizeof T[0]; i++) if (M.ev & T[i].ev) { snd_sfx(T[i].sfx); return; }
}
static void hud(void)
{
    scr_fill(1, 1, 80, 1, ' ', ATTR(WHITE, BLUE)); scr_fill(1, 24, 80, 1, ' ', ATTR(GRAY, BLACK));
    scr_put(2, 1, "MANHOLE", ATTR(YELLOW, BLUE)); scr_printf(13, 1, ATTR(WHITE, BLUE), "Score %07ld", M.score); scr_printf(31, 1, ATTR(WHITE, BLUE), "Level %d", M.level); scr_printf(43, 1, ATTR(WHITE, BLUE), "Lives %d", M.lives);
    if (M.parade) scr_printf(56, 1, ATTR(LCYAN, BLUE), "PARADE  %d safe", M.safe); else scr_printf(56, 1, ATTR(LCYAN, BLUE), "Safe %d of %d", M.safe > M.need ? M.need : M.safe, M.need);
    if (M.planks) scr_printf(2, 24, ATTR(YELLOW, BLACK), "Planks over every hole: %d", (M.planks + TICKS - 1) / TICKS);
    else scr_put(2, 24, "Arrows, or click a hole", ATTR(DGRAY, BLACK));
    hot(54, 24, "P pause", 'P', ATTR(GRAY, BLACK)); hot(63, 24, "M sound", 'M', ATTR(GRAY, BLACK)); hot(72, 24, "Q quit", 'Q', ATTR(GRAY, BLACK));
}
static void draw(void)
{
    int i, l = M.hole / 2, x = MH_HOLE_X(l, M.hole % 2), y = MH_LANE_Y(l) + 6;
    for (i = 0; i < 4; i++) if (M.planks > TICKS * 2 || (M.planks && M.tick / 4 % 2)) st_sprite(HD_PLANKS, MH_HOLE_X(i / 2, i % 2) - 24, MH_LANE_Y(i / 2));
    if (M.move) {
        int fl = M.from / 2, n = M.move;
        x += (MH_HOLE_X(fl, M.from % 2) - x) * n / 4; y += (MH_LANE_Y(fl) + 6 - y) * n / 4;
        st_sprite(HD_COVER, x - 24, y + 2); st_sprite(HD_WORKER + 1, x - 16, y + 4);
    } else { st_sprite(HD_WORKER, x - 16, y + 2); if (!M.planks) st_sprite(HD_COVER, x - 24, y - 6); }
    for (i = 0; i < MH_WALKERS; i++) if (M.walker[i].on) {
        const MhWalker *w = &M.walker[i];
        int up = w->fell ? 0 : w->hat > 5 ? 3 : 0, wet = w->fell && w->vy == 0;
        if (wet) { if (w->fell < 24) st_sprite(HD_SPLASH + (w->fell - 10 < 0 ? 0 : (w->fell - 10) / 6 % 3), (int)w->x - 16, MH_LANE_Y(w->lane) + 36); continue; }
        st_sprite(HD_WALKER + w->kind * 4 + (w->v < 0) * 2 + (int)((M.tick + i * 3) / (w->kind == MW_GRANNY ? 7 : 5) % 2), (int)w->x - 16 + (w->teeter ? (int)(M.tick % 2) * 4 - 2 : 0), (int)w->y - 47 - up);
    }
    if (M.state == MH_PLAY && !M.planks && (M.diff == EASY || M.level <= (M.diff == MEDIUM ? 5 : 2)) && (i = manhole_next(&M)) >= 0 && i != M.hole)       /* learning: where next? */
        st_sprite(HD_ARROW, MH_HOLE_X(i / 2, i % 2) - 16, MH_LANE_Y(i / 2) - 76 + (int)(M.tick / 4 % 2) * 4);
    hud();
}
static void over(void)
{
    static const char *const NOTE[] = { "", "GOT THE THIEF!", "The thief got away with it.", "PLANKS! Eight seconds of peace.", "The mayor thanks you!" };
    char b[80];
    if (M.state == MH_DONE) st_banner(12, "GAME OVER", ATTR(WHITE, RED));
    else if (M.state == MH_READY) {
        if (M.parade) snprintf(b, sizeof b, "LEVEL %d: THE PARADE! Nobody falls: 5,000.", M.level); else snprintf(b, sizeof b, "LEVEL %d: get %d people over", M.level, M.need);
        st_banner(12, b, ATTR(WHITE, M.parade ? MAGENTA : BLUE));
        if (M.level == 2) st_banner(14, "Stripes and a sack? A thief. Let that one fall!", ATTR(YELLOW, BLUE));
    }
    else if (M.state == MH_OOPS) st_banner(12, "SPLASH!", ATTR(WHITE, RED));
    else if (M.state == MH_CLEAR) { if (M.parade) snprintf(b, sizeof b, M.dropped ? "%d OF %d GOT OVER" : "PERFECT! ALL %d", M.dropped ? M.need - M.dropped : M.need, M.need); else snprintf(b, sizeof b, "ALL SAFE!"); st_banner(12, b, ATTR(WHITE, GREEN)); }
    else if (s_note_wait) st_banner(12, NOTE[s_note], s_note == 2 ? ATTR(WHITE, RED) : ATTR(YELLOW, GREEN));
}
static int done(void) { return M.state == MH_DONE; }
static long score(void) { return M.score; }
static const char *const HELP[] = {
    "Four open manholes, one cover. Hold it up from below when",
    "somebody is about to step on the hole.", "",
    "There is always time to save everybody. In the first levels an",
    "arrow shows where somebody steps next.",
    "Skateboards are fast, grannies aren't.", "",
    "The thief in stripes carries a sack: let that one fall for 200",
    "times the level. Let a thief get away and it costs you 100.",
    "Get the repairman with the yellow helmet across and planks cover",
    "every hole for a while. The mayor is worth 500 times the level.",
    "Every fourth level is a parade: 5,000 if nobody falls.",
    "Medium pays double, Hard triple. A new life at 15,000, then",
    "every 40,000.", "",
    "Up/Down pick the street, Left/Right the hole. Or click a hole.", NULL };
const Game GAME_MANHOLE = { PIC_MANHOLE, MUS_MANHOLE, 0, 1, 0, HELP, start, tick, draw, over, done, score, NULL, NULL, &M, sizeof M };
