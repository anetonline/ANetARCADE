/* A-Net Arcade -- Star Swarm, the rules.  See swarm.h. */
#include "swarm.h"
#include <math.h>
#include <string.h>
#define PI 3.14159265f

static unsigned rnd(Swarm *s, unsigned n) { s->rnd = s->rnd * 1103515245u + 12345u; return (s->rnd >> 16) % n; }
static void score(Swarm *s, int n)
{
    s->score += (long)n * (s->diff + 1);
    if (s->score >= s->next_life) { s->next_life += 40000; if (s->lives < 9) s->lives++; s->ev |= EV_LIFE; }
}
int swarm_left(const Swarm *s) { int i, n = 0; for (i = 0; i < SW_MAX; i++) if (s->foe[i].state != SW_GONE) n++; return n; }

/* ------------------------------------------------------------------ */
/*  Flight                                                             */
/* ------------------------------------------------------------------ */
/* the ways in, as points a smooth curve goes through; mirrored for the other side */
#define PTS 9
static const short PATH[6][PTS][2] = {
    { { 250, -60 }, { 260, 40 }, { 330, 130 }, { 470, 190 }, { 560, 150 }, { 530, 80 }, { 440, 90 }, { 380, 120 }, { 330, 60 } },
    { { -60, 290 }, { 60, 260 }, { 190, 200 }, { 250, 120 }, { 190, 60 }, { 110, 100 }, { 140, 180 }, { 240, 180 }, { 300, 70 } },
    { { -60, 60 }, { 80, 70 }, { 240, 100 }, { 380, 190 }, { 500, 210 }, { 570, 140 }, { 490, 80 }, { 400, 110 }, { 340, 60 } },
    { { 320, -60 }, { 310, 60 }, { 200, 160 }, { 90, 150 }, { 80, 70 }, { 180, 60 }, { 320, 150 }, { 420, 160 }, { 350, 60 } },
    /* a bonus wave flies through and is gone */
    { { -60, 40 }, { 80, 100 }, { 240, 210 }, { 400, 230 }, { 520, 150 }, { 420, 60 }, { 260, 90 }, { 120, 180 }, { -80, 240 } },
    { { 320, -60 }, { 220, 60 }, { 330, 150 }, { 430, 230 }, { 320, 270 }, { 210, 210 }, { 320, 130 }, { 520, 90 }, { 720, 30 } } };
static void on_path(int path, int mirror, float t, float *x, float *y)
{
    int i = (int)t, k;
    float u, w[4], X = 0, Y = 0;
    if (i > PTS - 2) i = PTS - 2;
    u = t - (float)i;
    w[0] = -.5f * u + u * u - .5f * u * u * u; w[1] = 1 - 2.5f * u * u + 1.5f * u * u * u; w[2] = .5f * u + 2 * u * u - 1.5f * u * u * u; w[3] = -.5f * u * u + .5f * u * u * u;
    for (k = 0; k < 4; k++) { int j = i + k - 1; j = j < 0 ? 0 : j > PTS - 1 ? PTS - 1 : j; X += w[k] * PATH[path][j][0]; Y += w[k] * PATH[path][j][1]; }
    *x = mirror ? FIELD_W - X : X; *y = Y;
}
static void slot(const Swarm *s, const SwFoe *f, float *x, float *y)       /* its place in the formation */
{
    float open = 1 + .06f * sinf(s->sway * 1.7f);                          /* it breathes */
    *x = FIELD_W / 2 + ((float)f->col - 4.5f) * 42 * open + 34 * sinf(s->sway);
    *y = 26 + (float)f->row * 28 * open;
}
static float speed(const Swarm *s) { int w = s->wave > 16 ? 16 : s->wave; return 4.1f + .17f * (float)w + .55f * (float)s->diff; }
static int toward(SwFoe *f, float x, float y, float v, float turn)         /* 1: there */
{
    float dx = x - f->x, dy = y - f->y, d = sqrtf(dx * dx + dy * dy), a = atan2f(dy, dx), e = a - f->a;
    if (d <= v * 1.3f) { f->x = x; f->y = y; return 1; }
    while (e > PI) e -= 2 * PI;
    while (e < -PI) e += 2 * PI;
    if (e > turn) e = turn;
    if (e < -turn) e = -turn;
    f->a += e;
    f->x += v * cosf(f->a); f->y += v * sinf(f->a);
    return 0;
}

/* ------------------------------------------------------------------ */
/*  Waves                                                              */
/* ------------------------------------------------------------------ */
static void foe(Swarm *s, int i, int kind, int col, int row, int path, int mirror, int wait)
{
    SwFoe *f = &s->foe[i];
    memset(f, 0, sizeof *f);
    f->kind = kind; f->hp = kind == SW_CHIEF ? 2 : 1; f->col = col; f->row = row; f->path = path; f->mirror = mirror; f->wait = wait; f->state = SW_WAIT;
    f->x = -100; f->y = -100; f->a = PI / 2;
}
static void wave(Swarm *s, int n)
{
    int i, k = 0;
    s->rnd = s->seed + (unsigned)n * 2654435761u;       /* a daily is the same for everybody, level by level */
    s->wave = n; s->bonus = n % 4 == 3; s->hits = s->perfect = 0;
    memset(s->foe, 0, sizeof s->foe); memset(s->bomb, 0, sizeof s->bomb); memset(s->shot, 0, sizeof s->shot); s->cap.on = 0;
    if (s->bonus) {
        for (i = 0; i < SW_MAX; i++) foe(s, i, i % 8 == 0 ? SW_CHIEF : i / 8 % 2 ? SW_WASP : SW_DRONE, 0, 0, 4 + (i / 8 + n / 4) % 2, i / 8 / 2 % 2 ^ (i & (n > 8)), 20 + i / 8 * 100 + i % 8 * 6);
        for (i = 0; i < SW_MAX; i++) s->foe[i].hp = 1;
    } else {
        /* five squads of eight: the middle of each row first */
        static const signed char PLACE[SW_MAX][3] = {
            { 4, 1, 1 }, { 5, 1, 1 }, { 4, 2, 1 }, { 5, 2, 1 }, { 4, 3, 0 }, { 5, 3, 0 }, { 4, 4, 0 }, { 5, 4, 0 },
            { 3, 0, 2 }, { 4, 0, 2 }, { 5, 0, 2 }, { 6, 0, 2 }, { 3, 1, 1 }, { 6, 1, 1 }, { 3, 2, 1 }, { 6, 2, 1 },
            { 2, 1, 1 }, { 7, 1, 1 }, { 2, 2, 1 }, { 7, 2, 1 }, { 1, 1, 1 }, { 8, 1, 1 }, { 1, 2, 1 }, { 8, 2, 1 },
            { 3, 3, 0 }, { 6, 3, 0 }, { 3, 4, 0 }, { 6, 4, 0 }, { 2, 3, 0 }, { 7, 3, 0 }, { 2, 4, 0 }, { 7, 4, 0 },
            { 1, 3, 0 }, { 8, 3, 0 }, { 1, 4, 0 }, { 8, 4, 0 }, { 0, 3, 0 }, { 9, 3, 0 }, { 0, 4, 0 }, { 9, 4, 0 } };
        for (i = 0; i < SW_MAX; i++) {
            int squad = i / 8;
            k = i % 8;
            foe(s, i, PLACE[i][2], PLACE[i][0], PLACE[i][1], (squad + n) % 4, squad == 0 || squad == 3 ? k % 2 : squad % 2, 20 + squad * 75 + (squad == 0 || squad == 3 ? k / 2 * 6 : k * 5));
        }
    }
    s->began = s->tick; s->dive_wait = 90; s->state = SW_READY; s->wait = TICKS * 2; s->ev |= EV_READY;
}
void swarm_new(Swarm *s, int diff, unsigned seed)
{
    memset(s, 0, sizeof *s);
    s->seed = seed; s->diff = diff; s->lives = diff == EASY ? 5 : diff == MEDIUM ? 3 : 2; s->next_life = 20000; s->x = FIELD_W / 2;
    wave(s, 1);
}

static void bomb(Swarm *s, const SwFoe *f)
{
    int i, max = 3 + s->diff + s->wave / 3;
    if (s->bonus || f->y > 230 || f->y < 0) return;
    if (max > SW_BOMBS) max = SW_BOMBS;
    for (i = 0; i < max; i++) if (!s->bomb[i].on) {
        SwShot *b = &s->bomb[i];
        float v = 4.4f + .14f * (float)(s->wave > 15 ? 15 : s->wave) + .5f * (float)s->diff;
        int sharp = rnd(s, 4) == 0 || s->tick - s->began > 60 * TICKS;         /* aimed right at you: no corner is safe */
        float most = sharp ? 5.5f : 2.4f;
        b->on = 1; b->x = f->x; b->y = f->y + 10; b->vy = v; b->vx = (s->x - f->x) / ((SW_SHIP_Y - b->y) / v) * (sharp ? 1.f : .55f);
        if (b->vx > most) b->vx = most;
        if (b->vx < -most) b->vx = -most;
        return;
    }
}
static void dive(Swarm *s, SwFoe *f)
{
    f->state = SW_DIVING; f->leg = 0; f->a = f->x < s->x ? -PI * .25f : -PI * .75f;      /* it peels off upward and loops over */
    f->tx = f->x + (f->x < s->x ? 70 : -70); f->ty = f->y + 60; s->ev |= EV_DIVE;
}
static void pick_divers(Swarm *s)
{
    int i, n = 0, at, sitting = 0;
    if (s->bonus || s->state != SW_PLAY || --s->dive_wait > 0) return;
    for (i = 0; i < SW_MAX; i++) { if (s->foe[i].state == SW_DIVING) n++; if (s->foe[i].state == SW_SIT) sitting++; }
    if (!sitting || n >= 2 + s->diff + s->wave / 4) { s->dive_wait = 10; return; }
    at = (int)rnd(s, (unsigned)sitting);
    for (i = 0; i < SW_MAX; i++) if (s->foe[i].state == SW_SIT && at-- == 0) {
        dive(s, &s->foe[i]);
        if (s->foe[i].kind == SW_CHIEF) {                            /* a chief brings the two nearest */
            int j, e = 0;
            for (j = 0; j < SW_MAX && e < 2; j++) if (s->foe[j].state == SW_SIT && s->foe[j].kind == SW_WASP && s->foe[j].row == 1 && s->foe[j].col >= s->foe[i].col - 1 && s->foe[j].col <= s->foe[i].col + 1) { dive(s, &s->foe[j]); e++; }
        }
        break;
    }
    s->dive_wait = 62 - s->diff * 10 - (s->wave > 14 ? 14 : s->wave) * 3 + (int)rnd(s, 30);
    if (s->tick - s->began > 60 * TICKS) s->dive_wait /= 2;            /* they lose patience */
    if (s->dive_wait < 8) s->dive_wait = 8;
}

static void ship_hit(Swarm *s)
{
    if (s->safe || s->state != SW_PLAY) return;
    if (s->shield) { s->shield = 0; s->safe = TICKS; s->ev |= EV_DENT; return; }
    if (s->twin) { s->twin = 0; s->safe = TICKS; s->ev |= EV_CRASH; return; }      /* only the wingman goes */
    s->state = SW_DOWN; s->wait = TICKS * 2; s->rapid = 0; s->ev |= EV_CRASH; s->lives--;
}
static void foe_down(Swarm *s, SwFoe *f)
{
    static const short WORTH[SW_KINDS][2] = { { 50, 100 }, { 80, 160 }, { 150, 400 } };
    if (--f->hp > 0) { s->ev |= EV_DENT; return; }
    s->ev |= EV_POP;
    score(s, s->bonus ? 100 : WORTH[f->kind][f->state != SW_SIT]);
    if (s->bonus) s->hits++;
    if (!s->bonus && f->kind == SW_CHIEF && f->state != SW_SIT && !s->cap.on) {
        s->cap.on = 1; s->cap.x = f->x; s->cap.y = f->y; s->cap.vy = 3; s->cap_kind = s->twin ? 1 + (int)rnd(s, 2) : (int)rnd(s, CAP_KINDS);
    }
    f->state = SW_GONE; f->boom = 12;
}

static void fly(Swarm *s, SwFoe *f)
{
    float x, y, v = speed(s);
    if (f->boom) f->boom--;
    switch (f->state) {
    case SW_WAIT:
        if (s->state == SW_READY) break;
        if (--f->wait <= 0) { f->state = SW_ENTER; f->t = 0; }
        break;
    case SW_ENTER:
        x = f->x; y = f->y;
        f->t += v / 98;
        on_path(f->path, f->mirror, f->t, &f->x, &f->y);
        if (x > -99) f->a = atan2f(f->y - y, f->x - x);
        if (!s->bonus && s->wave > 1 && rnd(s, 170) == 0) bomb(s, f);
        if (f->t >= PTS - 1) f->state = s->bonus ? SW_GONE : SW_JOIN;
        break;
    case SW_JOIN:
        slot(s, f, &x, &y);
        if (toward(f, x, y, v * 1.1f, .5f)) { f->state = SW_SIT; f->a = PI / 2; }
        break;
    case SW_SIT: slot(s, f, &f->x, &f->y); break;
    case SW_DIVING:
        if (f->leg == 0) { if (toward(f, f->tx, f->ty, v, .17f)) f->leg = 1; }
        else {
            if (f->leg == 1 && f->y > 235) f->leg = 2;                /* no more turning toward you down there */
            x = f->leg == 1 ? s->x + 46 * sinf(f->y / 34 + (float)f->col) : f->x + 60 * cosf(f->a); y = f->leg == 1 ? 290 : 420;
            toward(f, x, y, v, .075f);
            if (rnd(s, 34 - (unsigned)s->diff * 6) == 0) bomb(s, f);
        }
        if (f->y > FIELD_H + 30 || f->x < -60 || f->x > FIELD_W + 60) {
            f->y = -30; slot(s, f, &f->x, &y); f->a = PI / 2;
            if (swarm_left(s) <= 5 && s->state == SW_PLAY) { f->leg = 1; }      /* the last few never rest */
            else f->state = SW_JOIN;
        }
        break;
    }
}

static void control(Swarm *s, const Input *in)
{
    int i, max, fire = (in->held | in->go) & IN_FIRE || (in->click && in->point);
    float v = 7.2f, edge = s->twin ? 36 : 20;
    if (in->point) { float d = (float)in->mx - s->x; s->x += d > 13 ? 13 : d < -13 ? -13 : d; }
    else if (in->held & IN_LEFT || in->go & IN_LEFT) s->x -= v;
    else if (in->held & IN_RIGHT || in->go & IN_RIGHT) s->x += v;
    if (s->x < edge) s->x = edge;
    if (s->x > FIELD_W - edge) s->x = FIELD_W - edge;
    if (s->cool > 0) s->cool--;
    if (!fire || s->cool || s->state != SW_PLAY) return;
    max = s->rapid ? SW_SHOTS : s->twin ? 6 : 3;
    { int n = 0, k; for (i = 0; i < SW_SHOTS; i++) n += s->shot[i].on;
      if (n + (s->twin ? 2 : 1) > max) return;
      for (k = s->twin ? 0 : 1; k < 2; k++) for (i = 0; i < SW_SHOTS; i++) if (!s->shot[i].on) { s->shot[i].on = 1; s->shot[i].x = s->x + (s->twin ? (k ? 16.f : -16.f) : 0); s->shot[i].y = SW_SHIP_Y - 16; break; } }
    s->cool = s->rapid ? 4 : 7; s->ev |= EV_SHOT;
}

void swarm_tick(Swarm *s, const Input *in)
{
    int i, j;
    s->ev = 0;
    if (s->state == SW_DONE) return;
    s->tick++; s->sway += .022f;
    if (s->rapid) s->rapid--;
    if (s->safe) s->safe--;
    if (s->state == SW_READY && --s->wait <= 0) s->state = SW_PLAY;
    if (s->state != SW_DOWN) control(s, in);
    for (i = 0; i < SW_MAX; i++) fly(s, &s->foe[i]);
    pick_divers(s);

    for (i = 0; i < SW_SHOTS; i++) if (s->shot[i].on) {
        SwShot *b = &s->shot[i];
        b->y -= 15;
        if (b->y < -16) { b->on = 0; continue; }
        for (j = 0; j < SW_MAX; j++) {
            SwFoe *f = &s->foe[j];
            if (f->state >= SW_ENTER && fabsf(f->x - b->x) < 15 && fabsf(f->y - b->y) < 16) { b->on = 0; foe_down(s, f); break; }
        }
    }
    for (i = 0; i < SW_BOMBS; i++) if (s->bomb[i].on) {
        SwShot *b = &s->bomb[i];
        b->x += b->vx; b->y += b->vy;
        if (b->y > FIELD_H + 8) b->on = 0;
        else if (s->state == SW_PLAY && fabsf(b->y - SW_SHIP_Y) < 12 && fabsf(b->x - s->x) < (s->twin ? 28 : 12)) { b->on = 0; ship_hit(s); }
    }
    if (s->cap.on) {
        s->cap.y += s->cap.vy;
        if (s->cap.y > FIELD_H + 10) s->cap.on = 0;
        else if (s->state == SW_PLAY && fabsf(s->cap.y - SW_SHIP_Y) < 20 && fabsf(s->cap.x - s->x) < 30) {
            s->cap.on = 0; s->ev |= EV_CATCH; score(s, 200);
            if (s->cap_kind == CAP_TWIN) s->twin = 1; else if (s->cap_kind == CAP_SHIELD) s->shield = 1; else s->rapid = TICKS * 12;
        }
    }
    if (s->state == SW_PLAY && !s->bonus) for (i = 0; i < SW_MAX; i++) {
        SwFoe *f = &s->foe[i];
        if (f->state >= SW_ENTER && fabsf(f->y - SW_SHIP_Y) < 18 && fabsf(f->x - s->x) < (s->twin ? 36 : 22)) { f->hp = 1; foe_down(s, f); ship_hit(s); break; }
    }

    if (s->state == SW_DOWN) {
        if (--s->wait <= 0) {
            if (s->lives <= 0) { s->state = SW_DONE; s->ev |= EV_OVER; }
            else { s->state = SW_PLAY; s->x = FIELD_W / 2; s->safe = TICKS * 5 / 2; memset(s->bomb, 0, sizeof s->bomb); }
        }
    } else if (s->state == SW_PLAY && !swarm_left(s)) {
        s->state = SW_CLEAR; s->wait = s->bonus ? TICKS * 3 : TICKS * 3 / 2; s->last_hits = s->hits;
        if (s->bonus) { s->perfect = s->hits == SW_MAX; if (s->perfect) { score(s, 10000); s->ev |= EV_BONUS; } }
        else score(s, 500);
        s->ev |= EV_LEVEL;
    } else if (s->state == SW_CLEAR && --s->wait <= 0) wave(s, s->wave + 1);
}
