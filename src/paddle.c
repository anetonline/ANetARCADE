/* A-Net Arcade -- Paddle Battle, the rules.  See paddle.h. */
#include "paddle.h"
#include <math.h>
#include <string.h>
const char *const PB_NAME[PB_NAMES] = { "Rusty", "Bolts", "Gizmo", "Sparky", "Volt", "Turbo", "Titan", "The Champ" };

static unsigned rnd(Paddle *p, unsigned n) { p->rnd = p->rnd * 1103515245u + 12345u; return (p->rnd >> 16) % n; }
static float frnd(Paddle *p) { return (float)rnd(p, 2001) / 1000.f - 1; }        /* -1 to 1 */
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
float paddle_half(const PbSide *s) { return s->size == 0 ? 20.f : s->size == 2 ? 48.f : 32.f; }
static void score(Paddle *p, int n) { if (!p->two) p->score += n * (p->diff + 1); }

static void serve(Paddle *p)
{
    memset(p->ball, 0, sizeof p->ball);
    p->ball[0].on = 1; p->ball[0].x = FIELD_W / 2; p->ball[0].y = 60 + (float)rnd(p, FIELD_H - 120);
    if (p->bumpers) p->ball[0].x = FIELD_W / 2 + (p->serve ? 50 : -50);          /* clear of the bumpers */
    p->state = PB_SERVE; p->wait = TICKS; p->rally = 0; p->last = -1; p->aimed = 0;
}
static void match(Paddle *p, int n)
{
    int i;
    p->rnd = p->seed + (unsigned)n * 2654435761u;       /* a daily is the same for everybody, level by level */
    p->match = n; p->arena = n % 4; p->pts[0] = p->pts[1] = 0; p->winner = -1;
    memset(p->ball, 0, sizeof p->ball);
    for (i = 0; i < 2; i++) { memset(&p->side[i], 0, sizeof p->side[i]); p->side[i].y = FIELD_H / 2; p->side[i].size = 1; }
    p->bumpers = p->arena == 0 ? 0 : p->arena == 2 ? 1 : 2; p->bx = FIELD_W / 2;
    p->gift = -1; p->gift_wait = TICKS * 7; p->serve = (int)rnd(p, 2);
    p->state = PB_READY; p->wait = TICKS * 5 / 2; p->ev |= PE_READY;
}
void paddle_new(Paddle *p, int diff, int two, unsigned seed)
{
    memset(p, 0, sizeof *p);
    p->diff = diff; p->two = two; p->seed = seed; match(p, 0);
}
void paddle_again(Paddle *p) { match(p, p->match + 1); }

static void place(PbSide *s, float y)
{
    float h = paddle_half(s), was = s->y;
    s->y = clampf(y, h, FIELD_H - h); s->v = s->y - was;
}
void paddle_move(PbSide *s, const Input *in)
{
    float d = 0;
    if (in->point) d = clampf((float)in->my - s->y, -18, 18);
    else if ((in->held | in->go) & IN_UP) d = -(s->v < -2 ? 10.5f : 6);          /* a tap is a small step */
    else if ((in->held | in->go) & IN_DOWN) d = s->v > 2 ? 10.5f : 6;
    place(s, s->y + d);
}

/* past The Champ it's a second time around, and nobody stays forever */
static float beyond(const Paddle *p) { return p->two || p->match < PB_NAMES ? 0 : (float)(p->match - PB_NAMES + 1); }

/* where a ball will cross x, walls and all */
static float cross(const PbBall *b, float x)
{
    float y = b->y + b->vy * (x - b->x) / b->vx - PB_R, span = FIELD_H - 2 * PB_R;
    y = fmodf(y, 2 * span);
    if (y < 0) y += 2 * span;
    return (y > span ? 2 * span - y : y) + PB_R;
}
static void computer(Paddle *p)
{
    PbSide *s = &p->side[1];
    int i, n = p->match > 12 ? 12 : p->match, id = 0;
    float best = 1e9f, to = FIELD_H / 2, most = 4.6f + .45f * (float)n + .8f * (float)p->diff;
    for (i = 0; i < PB_BALLS; i++) {
        const PbBall *b = &p->ball[i];
        float t;
        if (!b->on || b->vx <= 0 || p->state != PB_PLAY) continue;
        t = (FIELD_W - PB_X - b->x) / b->vx;
        if (b->x < 250 - 14 * (float)n - 40 * (float)p->diff || t < 0 || t > best) continue;     /* the better they are, the sooner they see it */
        best = t; id = i + 1;
    }
    if (id) {
        const PbBall *b = &p->ball[id - 1];
        if (p->aimed != id * 1000 + p->rally) {     /* one guess for each shot: the wilder the ball, the worse */
            float miss = 1.42f - .035f * (float)n - .07f * (float)p->diff - .05f * beyond(p);
            if (miss < .9f) miss = .9f;
            miss *= 1 + .03f * (b->sp - 8) + (b->fire ? .25f : 0);
            p->aim = frnd(p) * miss * (paddle_half(s) + PB_R); p->aimed = id * 1000 + p->rally;
        }
        to = cross(b, FIELD_W - PB_X) + p->aim;
    } else most *= .6f;
    if (fabsf(to - s->y) < 2) place(s, s->y);
    else place(s, s->y + clampf(to - s->y, -most, most));
}

static void point(Paddle *p, int who)
{
    p->pts[who]++; p->serve = !who; p->ev |= who ? PE_POINT1 : PE_POINT0;
    if (who == 0) score(p, 100 * (p->match + 1));
    if (p->pts[who] < PB_WIN) return;
    p->winner = who; p->wait = TICKS * 3; p->ev |= who ? PE_WON1 : PE_WON0; p->gift = -1;
    memset(p->ball, 0, sizeof p->ball);
    if (p->two) p->state = PB_RESULT;
    else if (who) p->state = PB_DONE;
    else { p->state = PB_NEXT; score(p, 500 * (p->match + 1)); if (!p->pts[1]) { p->shutouts++; score(p, 1000); } }
}
static void aim(PbBall *b, float vx, float vy)                      /* that way, at its speed, never straight up and down */
{
    float v = b->sp * (b->fire ? 1.5f : 1), d = sqrtf(vx * vx + vy * vy);
    if (d < .001f) { vx = 1; d = 1; }
    vx /= d; vy /= d;
    if (fabsf(vx) < .4f) { vx = vx < 0 ? -.4f : .4f; vy = vy < 0 ? -.9165f : .9165f; }
    b->vx = vx * v; b->vy = vy * v;
}
static void take_gift(Paddle *p)
{
    int who = p->last, i, j;
    PbSide *me = &p->side[who], *foe = &p->side[!who];
    p->ev |= PE_GIFT;
    if (who == 0) score(p, 50);
    switch (p->gift) {
    case PG_BIG: me->size = 2; me->left = TICKS * 12; place(me, me->y); break;
    case PG_SMALL: foe->size = 0; foe->left = TICKS * 12; break;
    case PG_FIRE: me->fire = 1; break;
    case PG_MULTI:
        for (i = 0; i < PB_BALLS && !p->ball[i].on; i++) { }
        for (j = 0; j < PB_BALLS; j++) if (!p->ball[j].on) {
            p->ball[j] = p->ball[i]; p->ball[j].fire = 0; p->ball[j].sp *= .8f;
            aim(&p->ball[j], who ? -1.f : 1.f, (float)(j % 2 ? 1 : -1) * (.35f + .2f * (float)rnd(p, 3)));
        }
        break;
    }
    p->gift = -1; p->gift_wait = TICKS * (6 + (int)rnd(p, 6));
}
static void fly(Paddle *p, PbBall *b)
{
    float v = sqrtf(b->vx * b->vx + b->vy * b->vy);
    int n = (int)(v / 5) + 1, i, k;
    for (i = 0; i < n; i++) {
        b->x += b->vx / (float)n; b->y += b->vy / (float)n;
        if (b->y < PB_R) { b->y = PB_R; b->vy = fabsf(b->vy); p->ev |= PE_WALL; }
        if (b->y > FIELD_H - PB_R) { b->y = FIELD_H - PB_R; b->vy = -fabsf(b->vy); p->ev |= PE_WALL; }
        for (k = 0; k < p->bumpers; k++) {
            float dx = b->x - p->bx, dy = b->y - p->by[k], d = sqrtf(dx * dx + dy * dy), dot;
            if (d >= PB_BUMP + PB_R) continue;
            if (d < .01f) { dx = b->vx > 0 ? -1 : 1; dy = 0; d = 1; }
            dx /= d; dy /= d; dot = b->vx * dx + b->vy * dy;
            b->x = p->bx + dx * (PB_BUMP + PB_R); b->y = clampf(p->by[k] + dy * (PB_BUMP + PB_R), PB_R, FIELD_H - PB_R);
            if (dot < 0) { aim(b, b->vx - 2 * dot * dx, b->vy - 2 * dot * dy); p->ev |= PE_BUMP; }
        }
        for (k = 0; k < 2; k++) {
            PbSide *s = &p->side[k];
            float gap = k ? FIELD_W - PB_X - b->x : b->x - PB_X, h = paddle_half(s) + PB_R, rel = (b->y - s->y) / h;
            if ((k ? b->vx <= 0 : b->vx >= 0) || gap > 8 + PB_R || gap < -6 || fabsf(rel) > 1) continue;
            b->sp += .22f + (p->rally > 40 ? .25f : 0);
            if (b->sp > 15 + beyond(p) && p->rally <= 40) b->sp = 15 + beyond(p);
            if (b->sp > 32) b->sp = 32;
            b->fire = s->fire; if (s->fire) p->ev |= PE_FIRE;
            s->fire = 0; p->rally++; p->last = k; p->ev |= PE_HIT;
            if (k == 0) score(p, 10);
            { float a = rel * .92f + clampf(s->v, -10, 10) * .022f; aim(b, k ? -cosf(a) : cosf(a), sinf(a)); }
        }
        if (p->gift >= 0 && p->last >= 0 && fabsf(b->x - p->gx) < 22 && fabsf(b->y - p->gy) < 22) take_gift(p);
        if (b->x < -PB_R || b->x > FIELD_W + PB_R) { int who = b->x < 0; b->on = 0; point(p, who); return; }
    }
}

void paddle_tick(Paddle *p, const Input *in, const float *other)
{
    int i, n = 0;
    p->ev = 0;
    if (p->state == PB_DONE) return;
    p->tick++;
    for (i = 0; i < 2; i++) if (p->side[i].left && --p->side[i].left == 0) { p->side[i].size = 1; place(&p->side[i], p->side[i].y); }
    paddle_move(&p->side[0], in);
    if (other) place(&p->side[1], p->side[1].y + clampf(isfinite(*other) ? *other - p->side[1].y : 0, -18, 18));
    else computer(p);
    if (p->bumpers == 1) p->by[0] = FIELD_H / 2 + 120 * sinf((float)p->tick * .03f);
    else if (p->arena == 1) { p->by[0] = 88; p->by[1] = 264; }
    else { p->by[0] = 88 + 56 * sinf((float)p->tick * .035f); p->by[1] = 264 + 56 * sinf((float)p->tick * .035f); }
    switch (p->state) {
    case PB_READY: if (--p->wait <= 0) serve(p); break;
    case PB_SERVE:
        if (--p->wait > 0) break;
        p->ball[0].sp = 8 + .9f * (float)p->diff + .3f * (float)(p->match > 10 ? 10 : p->match) + .7f * beyond(p);
        aim(&p->ball[0], p->serve ? 1.f : -1.f, frnd(p) * .5f); p->state = PB_PLAY; p->ev |= PE_SERVE;
        break;
    case PB_PLAY:
        for (i = 0; i < PB_BALLS && p->state == PB_PLAY; i++) if (p->ball[i].on) fly(p, &p->ball[i]);
        if (p->state != PB_PLAY) break;
        if (--p->gift_wait <= 0) {
            if (p->gift >= 0) { p->gift = -1; p->gift_wait = TICKS * 5; }
            else { p->gift = (int)rnd(p, PG_KINDS); p->gift_wait = TICKS * 9; p->gx = FIELD_W / 2 + (rnd(p, 2) ? 1.f : -1.f) * (60 + (float)rnd(p, 90)); p->gy = 40 + (float)rnd(p, FIELD_H - 80); }
        }
        for (i = 0; i < PB_BALLS; i++) n += p->ball[i].on;
        if (!n) { p->state = PB_POINT; p->wait = TICKS * 2 / 3; }
        break;
    case PB_POINT: if (--p->wait <= 0) serve(p); break;
    case PB_NEXT: if (--p->wait <= 0) match(p, p->match + 1); break;
    }
}
