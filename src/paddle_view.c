/* A-Net Arcade -- Paddle Battle on the stage.  Everybody sees themselves on
 * the left: for the guest the picture is turned around. */
#include "games.h"
#include "paddle.h"
#include "paddle_view.h"
#include "duel.h"
#include "cards.h"
#include "stage.h"
#include "snd.h"
#include "hot.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#define LOST_MS 15000
#define EVS 16
typedef struct { Paddle p; unsigned ev[EVS]; int evn; } Packet;      /* the last ticks' events, so none is missed */
typedef struct { float y; int again; } Reply;
typedef char packet_fits[sizeof(Packet) <= DUEL_DATA ? 1 : -1];

static Paddle P;
static Packet s_pack;
static int s_mode, s_gone, s_heard_ev, s_again, s_their_again, s_their_pause, s_over_wait, s_started;
static PbSide s_me;                                                     /* the guest's own paddle, at once */
static float s_their_y;
static float s_trail[8][2];

void paddle_mode(int m) { s_mode = m; }
static void start(int d, unsigned seed)
{
    paddle_new(&P, d, s_mode != PV_COMPUTER, seed);
    memset(&s_pack, 0, sizeof s_pack); memset(s_trail, 0, sizeof s_trail);
    s_gone = s_heard_ev = s_again = s_their_again = s_their_pause = s_over_wait = 0; s_started = s_mode != PV_GUEST;
    s_me = P.side[1]; s_their_y = FIELD_H / 2;
}
static void sounds(unsigned ev)
{
    unsigned mine = s_mode == PV_GUEST ? PE_WON1 : PE_WON0, theirs = s_mode == PV_GUEST ? PE_WON0 : PE_WON1, got = s_mode == PV_GUEST ? PE_POINT1 : PE_POINT0;
    if (ev & mine) snd_sfx(SFX_LEVEL);
    else if (ev & theirs) snd_sfx(SFX_OVER);
    else if (ev & got) snd_sfx(SFX_HOME);
    else if (ev & (PE_POINT0 | PE_POINT1)) snd_sfx(SFX_MISS);
    else if (ev & PE_READY) snd_sfx(SFX_READY);
    else if (ev & PE_GIFT) snd_sfx(SFX_CATCH);
    else if (ev & PE_FIRE) snd_sfx(SFX_BURN);
    else if (ev & PE_HIT) snd_sfx(SFX_KNOCK);
    else if (ev & PE_BUMP) snd_sfx(SFX_BOING);
    else if (ev & PE_WALL) snd_sfx(SFX_TICK);
}
static int over_two(void) { return P.two && P.state == PB_RESULT; }
static void tick(const Input *in)
{
    int flags = 0;
    if (s_mode == PV_COMPUTER) { paddle_tick(&P, in, NULL); sounds(P.ev); }
    else {
        if (over_two() && in->go & IN_FIRE && !s_again) { s_again = 1; snd_sfx(SFX_SELECT); }
        if (s_mode == PV_HOST) {
            Reply r;
            if (duel_get(&r, sizeof r, &flags)) { s_their_y = r.y; s_their_again = r.again; s_their_pause = flags & DUEL_PAUSED; }
            if (flags & DUEL_LEFT) s_gone = 1;
            if (!s_gone && !s_their_pause && duel_quiet() < 2000) {
                paddle_tick(&P, in, &s_their_y); sounds(P.ev);
                s_pack.ev[s_pack.evn++ % EVS] = P.ev;
                if (over_two() && s_again && s_their_again) {
                    P.ev = 0; paddle_again(&P); sounds(P.ev); s_pack.ev[s_pack.evn++ % EVS] = P.ev; s_again = 0; s_their_again = 0;
                }
            }
            s_pack.p = P; duel_send(s_again ? DUEL_AGAIN : 0, &s_pack, sizeof s_pack);
        } else {
            Packet k;
            Reply r;
            if (duel_get(&k, sizeof k, &flags)) {
                unsigned ev = 0;
                int n = k.evn - s_heard_ev, was = P.match;
                if (n > EVS) n = EVS;
                for (; n > 0; n--) ev |= k.ev[(k.evn - n) % EVS];
                s_heard_ev = k.evn; P = k.p; s_their_again = flags & DUEL_AGAIN; s_their_pause = flags & DUEL_PAUSED;
                if (P.match != was || !s_started) { s_again = 0; s_started = 1; s_me = P.side[1]; }
                if (P.state == PB_READY) s_again = 0;
                sounds(ev);
            } else if (flags & DUEL_PAUSED) s_their_pause = 1;
            if (flags & DUEL_LEFT) s_gone = 1;
            s_me.size = P.side[1].size; s_me.fire = P.side[1].fire;
            paddle_move(&s_me, in);
            r.y = s_me.y; r.again = s_again;
            duel_send(0, &r, sizeof r);
        }
        if (duel_quiet() > LOST_MS && !s_their_pause) s_gone = 1;
        if (duel_quiet() > 60000) s_gone = 1;
        s_over_wait = over_two() ? s_over_wait + 1 : 0;
    }
    memmove(s_trail[1], s_trail[0], sizeof s_trail - sizeof s_trail[0]);
    s_trail[0][0] = P.ball[0].on && P.ball[0].fire ? P.ball[0].x : 0; s_trail[0][1] = P.ball[0].y;
}
static void waiting(void) { if (s_mode != PV_COMPUTER) { if (s_mode == PV_HOST) { s_pack.p = P; duel_send(DUEL_PAUSED, &s_pack, sizeof s_pack); } else { Reply r; r.y = s_me.y; r.again = 0; duel_send(DUEL_PAUSED, &r, sizeof r); } } }

static const char *foe_name(char *b, unsigned n)
{
    if (s_mode != PV_COMPUTER) pipe_plain(b, n, duel_name());
    else if (P.match < PB_NAMES) snprintf(b, n, "%s", PB_NAME[P.match]);
    else snprintf(b, n, "%s %d", PB_NAME[P.match % PB_NAMES], P.match / PB_NAMES + 1);
    return b;
}
static int flip(float x) { return (int)(s_mode == PV_GUEST ? FIELD_W - x : x); }
static void put(int id, float x, float y, int w, int h) { st_sprite(id, flip(x) - w / 2, (int)y - h / 2); }
static void draw(void)
{
    static const int H[3] = { 40, 64, 96 };
    int i, me = s_mode == PV_GUEST, x = 2;
    char b[HANDLE_MAX + 20], n[HANDLE_MAX + 1];
    st_sprite(HD_DIGIT + P.pts[me], 252, 14); st_sprite(HD_DIGIT + P.pts[!me], 356, 14);
    for (i = 0; i < P.bumpers; i++) put(HD_BUMPER, P.bx, P.by[i], 48, 48);
    if (P.gift >= 0 && P.gift_wait > TICKS * 2 - TICKS * 2 * (P.gift_wait / 4 % 2)) put(HD_GIFT + P.gift, P.gx, P.gy, 32, 32);
    for (i = 0; i < 2; i++) {
        const PbSide *s = me && i ? &s_me : &P.side[i];
        int mine = i == me;
        put((mine ? HD_PADA : HD_PADB) + s->size, i ? FIELD_W - PB_X : PB_X, s->y, 16, H[s->size]);
        if (s->fire && P.tick / 4 % 2) put(HD_EMBER, i ? FIELD_W - PB_X - 14.f : PB_X + 14.f, s->y, 16, 16);
    }
    for (i = 7; i > 0; i -= 2) if (s_trail[i][0] > 0) put(HD_EMBER, s_trail[i][0], s_trail[i][1], 16, 16);
    for (i = 0; i < PB_BALLS; i++) if (P.ball[i].on && (P.state != PB_SERVE || P.tick / 4 % 2)) put(P.ball[i].fire ? HD_FIREBALL : HD_BALL, P.ball[i].x, P.ball[i].y, 16, 16);
    scr_fill(1, 1, 80, 1, ' ', ATTR(WHITE, BLUE)); scr_fill(1, 24, 80, 1, ' ', ATTR(GRAY, BLACK));
    scr_put(2, 1, "PADDLE BATTLE", ATTR(YELLOW, BLUE));
    if (P.two) scr_printf(18, 1, ATTR(WHITE, BLUE), "First to 7");
    else { scr_printf(18, 1, ATTR(WHITE, BLUE), "Score %07d", P.score); scr_printf(35, 1, ATTR(WHITE, BLUE), "Match %d", P.match + 1); }
    snprintf(b, sizeof b, "You against %.28s", foe_name(n, sizeof n)); scr_put(79 - (int)strlen(b), 1, b, ATTR(LCYAN, BLUE));
    { const PbSide *s = me ? &s_me : &P.side[0];
      if (s->size == 2) { scr_put(x, 24, "Big", ATTR(LGREEN, BLACK)); x += 5; }
      if (s->size == 0) { scr_put(x, 24, "Small", ATTR(LRED, BLACK)); x += 7; }
      if (s->fire) { scr_put(x, 24, "Fire next", ATTR(YELLOW, BLACK)); x += 11; } }
    if (P.rally > 9) scr_printf(x, 24, ATTR(LCYAN, BLACK), "Rally %d", P.rally);
    scr_put(33, 24, "Up/Down or mouse", ATTR(DGRAY, BLACK)); hot(54, 24, "P pause", 'P', ATTR(GRAY, BLACK)); hot(63, 24, "M sound", 'M', ATTR(GRAY, BLACK)); hot(72, 24, "Q quit", 'Q', ATTR(GRAY, BLACK));
}
static void over(void)
{
    char b[120], n[HANDLE_MAX + 1];
    int me = s_mode == PV_GUEST;
    foe_name(n, sizeof n); n[28] = 0;
    if (s_gone) { snprintf(b, sizeof b, "%s has left the game", n); st_banner(12, b, ATTR(WHITE, RED)); }
    else if (P.two && s_their_pause) { snprintf(b, sizeof b, "%s has paused", n); st_banner(12, b, ATTR(WHITE, BLUE)); }
    else if (P.two && duel_quiet() > 2000) { snprintf(b, sizeof b, "Waiting for %s", n); st_banner(12, b, ATTR(WHITE, BLUE)); }
    else if (P.state == PB_READY) {
        if (P.two) snprintf(b, sizeof b, "You against %s. First to 7.", n);
        else snprintf(b, sizeof b, "MATCH %d: %s", P.match + 1, n);
        st_banner(14, b, ATTR(WHITE, BLUE));
    }
    else if (P.state == PB_NEXT) { snprintf(b, sizeof b, P.pts[1] ? "YOU BEAT %s!  %d - %d" : "SHUTOUT! YOU BEAT %s  %d - %d", n, P.pts[0], P.pts[1]); st_banner(12, b, ATTR(WHITE, GREEN)); }
    else if (P.state == PB_DONE) { snprintf(b, sizeof b, "GAME OVER   %s wins %d - %d", n, P.pts[1], P.pts[0]); st_banner(12, b, ATTR(WHITE, RED)); }
    else if (P.state == PB_RESULT) {
        if (P.winner == me) snprintf(b, sizeof b, "YOU WIN!  %d - %d", P.pts[me], P.pts[!me]); else snprintf(b, sizeof b, "%s wins  %d - %d", n, P.pts[!me], P.pts[me]);
        st_banner(11, b, ATTR(WHITE, P.winner == me ? GREEN : RED));
        if (s_again) snprintf(b, sizeof b, "Asked for a rematch. Waiting for %s", n);
        else snprintf(b, sizeof b, s_their_again ? "%s wants a rematch!  Space yes   Q leave" : "Space for a rematch   Q leave", n);
        st_banner(13, b, ATTR(YELLOW, BLUE));
        if (!s_again) hot_area(1, 2, 80, 22, ' ');
    }
}
static int done(void) { return s_gone || P.state == PB_DONE || s_over_wait > TICKS * 60; }
static long score(void) { return P.two ? 0 : P.score; }
static const char *const HELP[] = {
    "Get the ball past the other paddle. First to 7 wins the match.", "",
    "Hit it with the edge of your paddle for a sharp angle, or while",
    "moving to put some spin on it. It speeds up with every hit.", "",
    "Last one to touch the ball gets what it runs into:",
    "   green: a big paddle    red: a small one for the other side",
    "   blue: three balls      orange: your next hit burns", "",
    "Eight computer players, each better than the last. Then they",
    "come back faster. A point is worth 100 times the match, a match",
    "won 500 times, a shutout 1,000 more. Medium double, Hard triple.",
    "A game against a friend is for honor alone: no scores.", "",
    "Up/Down, W S or 8 2, or the mouse moves the paddle. If it keeps",
    "going by itself, press the same key again to stop it.", NULL };
const Game GAME_PADDLE = { PIC_PADDLE, MUS_PADDLE, 0, 2, IN_UP | IN_DOWN, HELP, start, tick, draw, over, done, score, NULL, waiting, &P, sizeof P };
