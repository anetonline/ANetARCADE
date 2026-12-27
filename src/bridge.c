/* A-Net Arcade -- Turtle Bridge, the rules.  See bridge.h. */
#include "bridge.h"
#include <math.h>
#include <string.h>
static unsigned rnd(Bridge *b, unsigned n) { b->rnd = b->rnd * 1103515245u + 12345u; return (b->rnd >> 16) % n; }
static int cap(int v, int most) { return v > most ? most : v; }
static void score(Bridge *b, int n)
{
    b->score += (long)n * (b->diff + 1);
    if (b->score >= b->next_life) { b->next_life += 40000; if (b->lives < 9) b->lives++; b->ev |= BE_LIFE; }
}
int bridge_ok(const Bridge *b, int s) { return s <= 0 || s >= BR_SPOTS - 1 || b->turtle[s].state != BT_UNDER; }

static void home(Bridge *b)
{
    b->spot = b->from = 0; b->hop = b->next = b->duck = 0; b->face = 1; b->packs = b->bonus ? 0 : 1; b->packing = 0; b->safe = TICKS * 2;
}
static void level(Bridge *b, int n)
{
    int i;
    b->rnd = b->seed + (unsigned)n * 2654435761u;       /* a daily is the same for everybody, level by level */
    b->level = n; b->bonus = n % 4 == 0; b->sold = b->fruit = 0; b->need = cap(4 + 2 * n, 20);
    b->time = b->time_max = b->bonus ? 25 * TICKS : (75 - 5 * b->diff) * TICKS;
    memset(b->turtle, 0, sizeof b->turtle); memset(b->fish, 0, sizeof b->fish); memset(b->drop, 0, sizeof b->drop);
    for (i = 0; i < BR_FISH; i++) b->fish[i].wait = 20 + i * 50;
    b->bird = 0; b->bird_wait = TICKS * 8; b->drop_wait = TICKS * (b->bonus ? 1 : 6);
    home(b); b->state = BR_READY; b->wait = TICKS * 2; b->ev |= BE_READY;
}
void bridge_new(Bridge *b, int diff, unsigned seed)
{
    memset(b, 0, sizeof *b);
    b->diff = diff; b->seed = seed; b->lives = diff == EASY ? 5 : diff == MEDIUM ? 4 : 3; b->next_life = 15000;
    level(b, 1);
}
static void fall(Bridge *b, unsigned ev)
{
    if (b->state != BR_PLAY) return;
    b->state = BR_FALLING; b->wait = TICKS * 3 / 2; b->ev |= ev; b->packs = 0; b->duck = 0;
    if (!b->bonus) b->lives--;                              /* in a fruit round it only costs time */
}

static void leap(Bridge *b, int d)
{
    int to = b->spot + d;
    static const int TICKS_FOR[BR_PACK + 1] = { 6, 7, 8, 10 };        /* a load slows you down */
    if (!d) return;
    if (to < 0) to = 0;
    if (to > BR_SPOTS - 1) to = BR_SPOTS - 1;
    if (to == b->spot) return;
    b->face = d < 0 ? -1 : 1;
    b->from = b->spot; b->spot = to; b->duck = 0; b->packing = 0;
    b->hop = b->hop_max = TICKS_FOR[b->packs] + (b->spot - b->from > 1 || b->spot - b->from < -1 ? 4 : 0);
    b->ev |= b->hop_max > TICKS_FOR[b->packs] ? BE_LONG : BE_HOP;
}
static void land(Bridge *b)
{
    int s = b->spot;
    if (!bridge_ok(b, s)) { fall(b, BE_SPLASH); return; }
    if (s == BR_SPOTS - 1) b->face = -1;
    if (s == 0) { b->face = 1; b->packing = 0; if (!b->bonus && !b->packs) { b->packs = 1; b->ev |= BE_PACK; } }
    if (s == BR_SPOTS - 1 && b->packs) {
        static const int WORTH[BR_PACK + 1] = { 0, 100, 250, 450 };
        b->last_sale = WORTH[b->packs] * cap(b->level, 10); score(b, b->last_sale); b->sold += b->packs; b->packs = 0; b->ev |= BE_SOLD;
    }
}

static void control(Bridge *b, const Input *in)
{
    int d = 0;
    if (in->go & IN_LEFT) d = -1;
    else if (in->go & IN_RIGHT) d = 1;
    else if (in->go & (IN_FIRE | IN_UP)) d = 2 * b->face;
    if (in->held & IN_FIRE && (d == 1 || d == -1)) d *= 2;
    if (in->click) { int s = (in->mx - BR_X(0) + 44) / 88 - b->spot; d = s > 2 ? 2 : s < -2 ? -2 : s; if (!s) b->duck = TICKS; }
    if ((in->go | in->held) & IN_DOWN && !b->hop) { if (b->duck < 4) b->duck = in->held & IN_DOWN ? 4 : 0; if (in->go & IN_DOWN) b->duck = TICKS * 2 / 3; }
    else if (b->duck) b->duck--;
    if (b->hop) { if (d) b->next = d; }
    else if (d) leap(b, d);
}

static void turtles(Bridge *b)
{
    int i, j, down = 0, n = cap(b->level, 14);
    int look = 30 - 5 * b->diff - n, under = 40 + 5 * b->diff + n;
    if (look < 11) look = 11;
    for (i = 1; i < BR_SPOTS - 1; i++) {
        BrTurtle *t = &b->turtle[i];
        if (t->state == BT_LOOK || t->state == BT_UNDER) down++;
        if (t->state == BT_UP || --t->left > 0) continue;
        switch (t->state) {
        case BT_LOOK: t->state = BT_UNDER; t->left = under + (int)rnd(b, 20); break;
        case BT_UNDER: t->state = BT_RISE; t->left = 8; break;
        default: t->state = BT_UP; break;
        }
    }
    for (j = 0; j < cap(1 + (b->level + b->diff) / 2, BR_FISH); j++) {
        BrFish *f = &b->fish[j];
        if (!f->on) {
            if (--f->wait > 0) continue;
            f->on = 1; f->last = -1; f->v = 2.4f + .12f * (float)n + (float)rnd(b, 12) / 10; f->y = 278 + (float)j * 16;
            if (rnd(b, 2)) { f->x = 108; } else { f->x = FIELD_W - 108; f->v = -f->v; }
        }
        f->x += f->v;
        if (f->x < 106 || f->x > FIELD_W - 106) { f->on = 0; f->wait = 15 + (int)rnd(b, 60); continue; }
        i = (int)((f->x - (float)BR_X(0) + 44) / 88);
        if (i < 1 || i > BR_SPOTS - 2 || i == f->last || fabsf(f->x - (float)BR_X(i)) > 14) continue;
        f->last = i;                                        /* right under a turtle: is it hungry? */
        if (b->bonus || b->turtle[i].state != BT_UP || down >= cap(2 + (b->level + b->diff) / 4, 4) || rnd(b, 100) >= (unsigned)(34 + 5 * b->diff + 2 * n)) continue;
        b->turtle[i].state = BT_LOOK; b->turtle[i].left = look; b->ev |= BE_LOOK; down++;
    }
}
static void sky(Bridge *b)
{
    int i, low = b->hop ? 0 : b->duck > 0;
    if (!b->bird) {
        if (!b->bonus && b->level >= 2 && --b->bird_wait <= 0) { b->bird = 1; b->bird_pack = 0; b->bird_v = 5 + .2f * (float)cap(b->level, 12) + (float)b->diff; b->bird_x = -40; if (rnd(b, 2)) { b->bird_x = FIELD_W + 40; b->bird_v = -b->bird_v; } b->ev |= BE_BIRD; }
    } else {
        float x = (float)BR_X(b->spot);
        if (b->hop) x += (float)(BR_X(b->from) - BR_X(b->spot)) * (float)b->hop / (float)b->hop_max;
        b->bird_x += b->bird_v;
        if (b->state == BR_PLAY && !low && !b->safe && b->spot > 0 && b->spot < BR_SPOTS - 1 && fabsf(b->bird_x - x) < 18) {
            b->safe = TICKS;
            if (b->packs) { b->packs--; b->bird_pack = 1; b->ev |= BE_STOLEN; }
            else fall(b, BE_BONK | BE_SPLASH);
        }
        if (b->bird_x < -50 || b->bird_x > FIELD_W + 50) { b->bird = 0; b->bird_wait = TICKS * (6 + (int)rnd(b, 7)) - cap(b->level, 12) * 6; }
    }
    if (b->bonus || b->level >= 3) if (--b->drop_wait <= 0) {
        for (i = 0; i < BR_DROPS && b->drop[i].on; i++) { }
        if (i < BR_DROPS) {
            BrDrop *d = &b->drop[i];
            d->on = 1; d->y = 40; d->warn = b->bonus ? 6 : 26 - b->diff * 3; d->kind = b->bonus ? BD_MANGO + (int)rnd(b, 3) : BD_COCONUT;
            d->v = b->bonus ? 3.4f + (float)rnd(b, 20) / 10 : 6; d->spot = 1 + (int)rnd(b, 5);
            if (!b->bonus && b->spot > 0 && b->spot < BR_SPOTS - 1 && rnd(b, 2)) d->spot = b->spot;        /* the monkey aims */
        }
        b->drop_wait = b->bonus ? 14 + (int)rnd(b, 12) : TICKS * 5 - cap(b->level, 12) * 7 + (int)rnd(b, 60);
    }
    for (i = 0; i < BR_DROPS; i++) if (b->drop[i].on) {
        BrDrop *d = &b->drop[i];
        int here = b->state == BR_PLAY && d->spot == b->spot && b->hop < 3;
        if (d->warn > 0) { d->warn--; continue; }
        d->y += d->v;
        if (here && d->y > BR_FEET - 52 && d->y < BR_FEET) {
            if (d->kind != BD_COCONUT) { static const int W[] = { 0, 100, 150, 300 }; score(b, W[d->kind] * cap((b->level + 3) / 4, 5)); b->fruit++; b->ev |= BE_FRUIT; d->on = 0; continue; }
            if (!b->safe) { d->on = 0; fall(b, BE_BONK | BE_SPLASH); continue; }
        }
        if (d->y > BR_FEET + 14) d->on = 0;
    }
}

void bridge_tick(Bridge *b, const Input *in)
{
    b->ev = 0;
    if (b->state == BR_DONE) return;
    b->tick++;
    if (b->safe) b->safe--;
    if (b->state == BR_READY && --b->wait <= 0) b->state = BR_PLAY;
    if (b->state != BR_CLEAR) { turtles(b); if (b->state != BR_READY) sky(b); }
    if (b->state == BR_PLAY) {
        control(b, in);
        if (b->hop && --b->hop == 0) { land(b); if (b->state == BR_PLAY && b->next) leap(b, b->next); b->next = 0; }
        if (b->state == BR_PLAY && !b->hop) {
            if (!bridge_ok(b, b->spot)) fall(b, BE_SPLASH);
            if (b->spot == 0 && !b->bonus && b->packs < BR_PACK && ++b->packing >= TICKS * 2 / 3) { b->packs++; b->packing = 0; b->ev |= BE_PACK; }      /* wait and you carry more */
        }
        if (b->state == BR_PLAY && !b->bonus && b->sold >= b->need) {
            b->state = BR_CLEAR; b->wait = TICKS * 2; b->ev |= BE_LEVEL; score(b, b->time / TICKS * 20 * cap(b->level, 10));
        } else if (--b->time <= 0) {
            if (b->bonus) { if (b->state == BR_PLAY) { b->state = BR_CLEAR; b->wait = TICKS * 2; b->ev |= BE_LEVEL; } else b->time = 1; }
            else { fall(b, BE_OVER); b->time = b->time_max / 2; }           /* the boat left: a life, and half the time to finish */
        } else if (b->time == 10 * TICKS && !b->bonus) b->ev |= BE_HURRY;
    } else if (b->state == BR_FALLING && --b->wait <= 0) {
        if (b->lives <= 0) { b->state = BR_DONE; b->ev |= BE_OVER; }
        else { home(b); b->state = BR_PLAY; }
    } else if (b->state == BR_CLEAR && --b->wait <= 0) level(b, b->level + 1);
}
