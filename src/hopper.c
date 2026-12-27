/* A-Net Arcade -- Hopper, the rules.  See hopper.h. */
#include "hopper.h"
#include <string.h>
#include <stdlib.h>

static unsigned rnd(Hopper *h, unsigned n) { h->rnd = h->rnd * 1103515245u + 12345u; return (h->rnd >> 16) % n; }
int hopper_mult(const Hopper *h) { return h->diff + 1; }
static void score(Hopper *h, int n)
{
    h->score += (long)n * hopper_mult(h);
    if (h->score >= h->next_life) { h->next_life += 20000; if (h->lives < 9) h->lives++; h->ev |= EV_LIFE; }
}
/* a dive takes six seconds: three up, one going down, one and a half under, half coming back */
int hopper_under(const Hopper *h, const HpThing *t)
{
    int p;
    if (t->kind != HP_TURTLES || !t->diver) return 0;
    p = (int)((h->tick + t->diver * 47) % 180);
    return p < 90 ? 0 : p < 120 || p >= 165 ? 1 : 2;
}

static void lane(Hopper *h, int y, int kind, int n, int w, int v)
{
    HpLane *l = &h->lane[y];
    int i, gap;
    l->n = n; l->v = v; l->span = FIELD_W + w + 16;
    gap = l->span / n;
    for (i = 0; i < n; i++) {
        l->t[i].kind = kind; l->t[i].w = w; l->t[i].diver = 0;
        l->t[i].x = (i * gap + (int)rnd(h, gap > w + 72 ? (unsigned)(gap - w - 72) : 1)) * 16;
    }
}
static void lanes(Hopper *h)
{
    int lv = h->level > 10 ? 10 : h->level, k = 16 * (10 + lv + h->diff * 2) / 12, i, busy = lv > 2 ? 1 : 0;
    #define V(units) ((units) * k / 10)       /* units: tenths of a unit a tick */
    lane(h, 1, HP_LOG, lv > 5 ? 3 : 4, 96, V(17));
    lane(h, 2, HP_TURTLES, 4, 96, -V(20));
    lane(h, 3, HP_LOG, lv > 6 ? 2 : 3, 160, V(25));
    lane(h, 4, HP_TURTLES, 5, 64, -V(15));
    lane(h, 6, HP_TRUCK, lv > 3 ? 4 : 3, 80, -V(14));
    lane(h, 7, HP_RACER, 1 + busy + (lv > 6), 48, V(42));
    lane(h, 8, HP_TAXI, 3 + busy, 48, -V(19));
    lane(h, 9, HP_CAR, 3 + busy, 48, V(13));
    for (i = 0; i < h->lane[2].n; i++) if (i % 4 == 1 || (lv > 3 && i % 4 == 3)) h->lane[2].t[i].diver = i + 1;
    for (i = 0; i < h->lane[4].n; i++) if (lv > 1 && i % 4 == 2) h->lane[4].t[i].diver = i + 1;
    if (lv > 3) h->lane[1].t[0].kind = HP_CROC;              /* its back carries you, its mouth doesn't */
    #undef V
}
static void frog(Hopper *h)
{
    h->x = (FIELD_W - HP_FROG) / 2 * 16; h->y = h->best_y = HP_LANES - 1; h->hop = 0; h->face = IN_UP;
    h->time = h->time_max; h->carrying = 0; h->state = HP_PLAY;
}
static void level(Hopper *h, int n)
{
    h->rnd = h->seed + (unsigned)n * 2654435761u;       /* a daily is the same for everybody, level by level */
    h->level = n;
    memset(h->home, 0, sizeof h->home); h->homes = 0;
    h->fly = h->croc = -1; h->fly_t = 200; h->croc_t = 400; h->snake = 0; h->friend_lane = 0;
    h->time_max = (h->diff == EASY ? 50 : h->diff == MEDIUM ? 40 : 32) * TICKS - (n > 10 ? 10 : n - 1) * TICKS;
    lanes(h); frog(h);
}
void hopper_new(Hopper *h, int diff, unsigned seed)
{
    memset(h, 0, sizeof *h);
    h->seed = seed; h->diff = diff; h->lives = diff == EASY ? 5 : diff == MEDIUM ? 3 : 2; h->next_life = 20000;
    level(h, 1);
}

static void die(Hopper *h, int how)
{
    if (h->state != HP_PLAY) return;
    h->state = HP_DYING; h->wait = TICKS * 3 / 2; h->how = how; h->hop = 0; h->carrying = 0;
    h->ev |= how == HP_BY_WATER || how == HP_BY_EDGE ? EV_SPLASH : EV_SQUASH;
}
static int thing_x(const HpThing *t) { return t->x / 16 - t->w; }           /* its left edge on the field */

/* the log or turtles under the frog's middle; NULL: water */
static HpThing *floating(Hopper *h)
{
    HpLane *l = &h->lane[h->y];
    int i, m = h->x / 16 + HP_FROG / 2;
    for (i = 0; i < l->n; i++) {
        int x = thing_x(&l->t[i]);
        if (m >= x - 4 && m < x + l->t[i].w + 4) return hopper_under(h, &l->t[i]) == 2 ? NULL : &l->t[i];
    }
    return NULL;
}
static void arrive(Hopper *h)
{
    int i, m = h->x / 16;
    for (i = 0; i < HP_HOMES; i++) if (abs(m - HP_HOME_X(i)) <= 18) break;
    if (i == HP_HOMES || h->home[i] || h->croc == i) { die(h, i < HP_HOMES && h->croc == i ? HP_BY_CROC : HP_BY_EDGE); return; }
    h->home[i] = 1; h->homes++;
    score(h, 50 + h->time * 2 / TICKS * 10);
    if (h->fly == i) { score(h, 200); h->fly = -1; h->fly_t = 300; h->ev |= EV_BONUS; }
    if (h->carrying) { score(h, 200); h->ev |= EV_BONUS; }
    h->ev |= EV_HOME;
    if (h->homes == HP_HOMES) { score(h, 1000); h->ev |= EV_LEVEL; h->state = HP_CLEARED; h->wait = TICKS * 2; }
    else frog(h);
}
static void step(Hopper *h, unsigned go)
{
    int x = h->x, y = h->y;
    if (go & IN_UP) y--; else if (go & IN_DOWN) y++; else if (go & IN_LEFT) x -= HP_FROG * 16; else x += HP_FROG * 16;
    h->face = go & IN_UP ? IN_UP : go & IN_DOWN ? IN_DOWN : go & IN_LEFT ? IN_LEFT : IN_RIGHT;
    if (y >= HP_LANES) return;
    if (x < 0) x = 0;
    if (x > (FIELD_W - HP_FROG) * 16) x = (FIELD_W - HP_FROG) * 16;
    if (x == h->x && y == h->y) return;
    h->from_x = h->x; h->from_y = h->y; h->x = x; h->y = y; h->hop = HP_HOP; h->ev |= EV_HOP;
}
static void creatures(Hopper *h)
{
    int i;
    if (--h->fly_t <= 0) {
        if (h->fly >= 0) { h->fly = -1; h->fly_t = 150 + (int)rnd(h, 200); }
        else { i = (int)rnd(h, HP_HOMES); if (!h->home[i] && i != h->croc) { h->fly = i; h->fly_t = 210; } else h->fly_t = 10; }
    }
    if (h->level > 2 && --h->croc_t <= 0) {
        if (h->croc >= 0) { h->croc = -1; h->croc_t = 240 + (int)rnd(h, 300); }
        else { i = (int)rnd(h, HP_HOMES); if (!h->home[i] && i != h->fly) { h->croc = i; h->croc_t = 150; } else h->croc_t = 10; }
    }
    if (h->snake) {
        h->snake_x += h->snake_v;
        if (h->snake_x < -64 * 16 || h->snake_x > FIELD_W * 16) h->snake = 0;
    } else if (h->level > 1 && rnd(h, 400) == 0 && h->y != 5) {
        h->snake = 1; h->snake_v = (rnd(h, 2) ? 1 : -1) * (24 + 2 * (h->level > 10 ? 10 : h->level));
        h->snake_x = h->snake_v > 0 ? -64 * 16 : FIELD_W * 16;
    }
    if (!h->friend_lane && !h->carrying && rnd(h, 500) == 0) { h->friend_lane = 3; h->friend_log = (int)rnd(h, (unsigned)h->lane[3].n); }
}

void hopper_tick(Hopper *h, const Input *in)
{
    int i, j;
    h->ev = 0;
    if (h->state == HP_DONE) return;
    h->tick++;
    for (i = 1; i < HP_LANES; i++) for (j = 0; j < h->lane[i].n; j++) {
        HpThing *t = &h->lane[i].t[j];
        int span = h->lane[i].span * 16;
        t->x += h->lane[i].v;
        if (t->x >= span) t->x -= span; else if (t->x < 0) t->x += span;
    }
    if (h->state != HP_PLAY) {
        if (--h->wait > 0) return;
        if (h->state == HP_CLEARED) level(h, h->level + 1);
        else if (--h->lives <= 0) { h->lives = 0; h->state = HP_DONE; h->ev |= EV_OVER; }
        else frog(h);
        return;
    }
    creatures(h);
    if (--h->time <= 0) { die(h, HP_BY_TIME); return; }
    if (h->time == 8 * TICKS) h->ev |= EV_HURRY;
    if (h->hop) h->hop--;
    else if (in->go & (IN_UP | IN_DOWN | IN_LEFT | IN_RIGHT)) step(h, in->go);
    if (h->hop) return;                                      /* in the air */

    if (h->y < h->best_y) { score(h, 10 * (h->best_y - h->y)); h->best_y = h->y; }   /* only for new ground */
    if (h->y == 0) { arrive(h); return; }
    if (h->y < 5) {
        HpThing *t = floating(h);
        if (!t) { die(h, HP_BY_WATER); return; }
        if (t->kind == HP_CROC && h->x / 16 + HP_FROG / 2 > thing_x(t) + t->w - 26) { die(h, HP_BY_CROC); return; }
        h->x += h->lane[h->y].v;
        if (h->x < -(HP_FROG / 2) * 16 || h->x > (FIELD_W - HP_FROG / 2) * 16) { die(h, HP_BY_EDGE); return; }
        if (h->friend_lane == h->y && !h->carrying && t == &h->lane[h->y].t[h->friend_log]) { h->carrying = 1; h->friend_lane = 0; h->ev |= EV_FRIEND; }
    } else if (h->y == 5) {
        if (h->snake && h->x / 16 + 26 > h->snake_x / 16 + 6 && h->x / 16 + 6 < h->snake_x / 16 + 58) die(h, HP_BY_SNAKE);
    } else if (h->y < HP_LANES - 1) {
        const HpLane *l = &h->lane[h->y];
        for (i = 0; i < l->n; i++) { int x = thing_x(&l->t[i]); if (h->x / 16 + 26 > x + 2 && h->x / 16 + 6 < x + l->t[i].w - 2) { die(h, HP_BY_CAR); break; } }
    }
}
