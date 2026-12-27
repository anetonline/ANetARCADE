/* A-Net Arcade -- Dot Muncher on the stage. */
#include "games.h"
#include "muncher.h"
#include "stage.h"
#include "snd.h"
#include "hot.h"
#include <stdio.h>
#include <string.h>
static Muncher M;
static unsigned char s_shown[MU_H][MU_W];                /* the dots that are in the picture */
static int s_level, s_chew;
static void start(int d, unsigned seed) { muncher_new(&M, d, seed); s_level = 0; }
static void tick(const Input *in)
{
    static const struct { unsigned ev; int sfx; } T[] = { { UE_OVER, SFX_OVER }, { UE_CAUGHT, SFX_SQUASH }, { UE_LIFE, SFX_LIFE }, { UE_PERFECT, SFX_BONUS }, { UE_LEVEL, SFX_LEVEL }, { UE_READY, SFX_READY }, { UE_SPOOK, SFX_GULP }, { UE_SNACK, SFX_BONUS },
                                                          { UE_CHILI, SFX_BURN }, { UE_ICE, SFX_CATCH }, { UE_POWER, SFX_POWER }, { UE_BACK, SFX_BUBBLE } };
    unsigned i;
    muncher_tick(&M, in);
    for (i = 0; i < sizeof T / sizeof T[0]; i++) if (M.ev & T[i].ev) { snd_sfx(T[i].sfx); return; }
    if (M.ev & UE_DOT && (s_chew ^= 1)) snd_sfx(SFX_MUNCH);
}
static void hud(void)
{
    int x = 2;
    scr_fill(1, 1, 80, 1, ' ', ATTR(WHITE, BLUE)); scr_fill(1, 24, 80, 1, ' ', ATTR(GRAY, BLACK));
    scr_put(2, 1, "DOT MUNCHER", ATTR(YELLOW, BLUE)); scr_printf(16, 1, ATTR(WHITE, BLUE), "Score %07ld", M.score); scr_printf(33, 1, ATTR(WHITE, BLUE), "Level %d", M.level); scr_printf(44, 1, ATTR(WHITE, BLUE), "Lives %d", M.lives);
    if (M.feast) scr_printf(56, 1, ATTR(LCYAN, BLUE), "FEAST  %d seconds", (M.time + TICKS - 1) / TICKS); else scr_printf(56, 1, ATTR(LCYAN, BLUE), "Dots %d", M.dots);
    if (M.scare) { scr_printf(x, 24, ATTR(LBLUE, BLACK), "Eat them! %d", (M.scare + TICKS - 1) / TICKS); x += 14; }
    if (M.fast) { scr_put(x, 24, "Chili!", ATTR(LRED, BLACK)); x += 8; }
    if (M.ice) scr_put(x, 24, "Frozen!", ATTR(LCYAN, BLACK));
    scr_put(33, 24, "Arrows or click", ATTR(DGRAY, BLACK)); hot(54, 24, "P pause", 'P', ATTR(GRAY, BLACK)); hot(63, 24, "M sound", 'M', ATTR(GRAY, BLACK)); hot(72, 24, "Q quit", 'Q', ATTR(GRAY, BLACK));
}
static int look(int d) { return d == IN_UP ? 0 : d == IN_LEFT ? 1 : d == IN_DOWN ? 2 : 3; }
static void draw(void)
{
    int x, y, i, power = M.tick / 8 % 2 == 0, stamped = 0, px = (int)muncher_px(&M.me), py = (int)muncher_py(&M.me);
    if (s_level != M.level) { s_level = M.level; st_picture(PIC_MAZE1 + M.maze); memset(s_shown, 0, sizeof s_shown); }
    for (y = 0; y < MU_H; y++) for (x = 0; x < MU_W; x++) {      /* the small dots belong to the picture; only what changes is sent */
        int want = M.dot[y][x] == 1;
        if (want == s_shown[y][x]) continue;
        s_shown[y][x] = (unsigned char)want; st_stamp(want ? HD_DOT : HD_NODOT, MU_X(x) - 8, MU_X(y) - 8); stamped = 1;
    }
    if (stamped) st_stamped();
    for (y = 0; y < MU_H && (power || M.state != MU_PLAY); y++) for (x = 0; x < MU_W; x++) if (M.dot[y][x] == 2) st_sprite(HD_POWER, MU_X(x) - 8, MU_X(y) - 8);
    if (M.snack >= 0 && (M.snack_wait > TICKS * 2 || M.tick / 4 % 2)) st_sprite(HD_SNACK + M.snack, MU_X(19) - 16, MU_X(13) - 16);
    if (M.state == MU_CAUGHT && M.wait < TICKS * 3 / 2) {
        int t = TICKS * 3 / 2 - M.wait;
        if (t < 20) st_sprite(HD_MUNCH + (t / 2 % 4) * 3 + 2, px - 16, py - 16); else if (t < 32) st_sprite(HD_POP + (t - 20) / 3, px - 24, py - 24);
    } else if (M.state != MU_DONE && M.state != MU_CAUGHT) { static const int MOUTH[4] = { 0, 1, 2, 1 }; st_sprite(HD_MUNCH + look(M.me.dir) * 3 + (M.moving && M.state == MU_PLAY ? MOUTH[M.tick / 2 % 4] : 1), px - 16, py - 16); }
    if (M.state == MU_CAUGHT && M.wait >= TICKS * 3 / 2) st_sprite(HD_MUNCH + look(M.me.dir) * 3 + 2, px - 16, py - 16);
    if (!M.feast && M.state != MU_CLEAR && (M.state != MU_CAUGHT || M.wait >= TICKS * 3 / 2)) for (i = MU_SPOOKS - 1; i >= 0; i--) {
        const MuSpook *g = &M.spook[i];
        int f = (int)(M.tick / 6 % 2), gx = (int)muncher_px(&g->p), gy = (int)muncher_py(&g->p);
        if (g->state == MG_HOUSE) { gx = MU_X(19) + (i - 2) * 32; gy = MU_X(10) + (int)((M.tick / 8 + i) % 2) * 3; }
        else if (g->state == MG_LEAVE || g->state == MG_ENTER) gy += (int)(g->hy * 16);
        if (g->state != MG_EYES && g->state != MG_ENTER) st_sprite(g->scared ? HD_SCARED + (M.scare < TICKS * 2 && M.tick / 5 % 2 ? 2 : 0) + f : HD_SPOOK + i * 2 + f, gx - 16, gy - 16);
        if (!g->scared) st_sprite(HD_EYES + look(g->p.dir), gx - 16, gy - 10);
    }
    hud();
}
static void over(void)
{
    static const char *const WHAT[SN_KINDS] = { "Cherries", "A berry", "An orange", "Melon", "A star", "CHILI! You're fast", "ICE! They can't move" };
    char b[80];
    if (M.state == MU_DONE) st_banner(17, "GAME OVER", ATTR(WHITE, RED));
    else if (M.state == MU_READY) {
        if (M.feast) snprintf(b, sizeof b, "LEVEL %d: A FEAST! No spooks, 45 seconds. All of it: 5,000.", M.level); else snprintf(b, sizeof b, "LEVEL %d   READY!", M.level);
        st_banner(17, b, ATTR(YELLOW, M.feast ? MAGENTA : BLUE));
    }
    else if (M.state == MU_CLEAR) st_banner(17, M.feast && M.dots ? "TIME!" : M.feast ? "EVERY LAST DOT! 5,000" : "LEVEL CLEARED", ATTR(WHITE, GREEN));
    else if (M.gain_wait && M.gain_x == MU_X(19) && M.gain_y == MU_X(13)) { snprintf(b, sizeof b, "%s +%d", (M.gain_wait > 0 ? M.fast ? WHAT[SN_CHILI] : M.ice ? WHAT[SN_ICE] : WHAT[M.level > 9 ? SN_STAR : (M.level - 1) / 2] : ""), M.gain); st_banner(17, b, ATTR(YELLOW, GREEN)); }
    else if (M.gain_wait) { snprintf(b, sizeof b, "+%d", M.gain); st_banner(12, b, ATTR(YELLOW, BLUE)); }
}
static int done(void) { return M.state == MU_DONE; }
static long score(void) { return M.score; }
static const char *const HELP[] = {
    "Eat every dot in the maze: 10 each. Four spooks don't like it.", "",
    "Red Grump follows you, and hurries when few dots are left. Pink",
    "Sly goes where you're going. Blue Dizzy never knows. Orange Shy",
    "loses his nerve when he gets close.", "",
    "A big dot turns them blue for a while: eat them for 200, 400,",
    "800 and 1,600. They come back.",
    "Under the house: fruit, then chili (you're fast) or ice (they",
    "can't move, and can't hurt you).",
    "Every fourth level is a feast without spooks: 5,000 for it all.",
    "Medium pays double, Hard triple. A new life at 15,000, then",
    "every 40,000.", "",
    "Arrows, W A S D or 8 4 6 2, a bit before the corner is fine. Or",
    "click a place, and the Muncher finds the way.", NULL };
const Game GAME_MUNCHER = { PIC_MAZE1, MUS_MUNCHER, 0, 1, 0, HELP, start, tick, draw, over, done, score, NULL, NULL, &M, sizeof M };
