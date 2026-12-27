/* Robots play Hopper: one looks ahead by trying its moves on a copy, one hits
 * keys at random, one farms up/down.  Checks the rules never go wrong. */
#include "../src/hopper.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static void check(const Hopper *h)
{
    int i, n = 0;
    for (i = 0; i < HP_HOMES; i++) n += h->home[i];
    assert(n == h->homes && h->lives >= 0 && h->lives <= 9 && h->score >= 0 && h->y >= 0 && h->y < HP_LANES);
    assert(h->state == HP_DONE || h->lives > 0);
    assert(h->x >= -HP_FROG * 16 && h->x <= FIELD_W * 16 && (h->fly < 0 || h->fly != h->croc));
}
static int dead(const Hopper *h, int homes, int level) { return h->state == HP_DYING || h->state == HP_DONE || (0 & homes & level); }
/* how good things look `deep` moves from now */
static int look(const Hopper *h, int deep)
{
    static const unsigned M[] = { IN_UP, 0, IN_LEFT, IN_RIGHT, IN_DOWN };
    int best = -100000, i, k;
    if (dead(h, 0, 0)) return -50000 - deep * 100;
    if (h->state == HP_CLEARED) return 90000;
    if (!deep) { int d = 640, m; for (m = 0; m < HP_HOMES; m++) if (!h->home[m] && abs(h->x / 16 - HP_HOME_X(m)) < d) d = abs(h->x / 16 - HP_HOME_X(m)); return h->homes * 5000 - h->y * 100 - (h->y < 5 ? d / 4 : 0); }
    for (i = 0; i < 5; i++) {
        Hopper c = *h; Input in = { M[i], 0 }; int v;
        for (k = 0; k < 6; k++) { hopper_tick(&c, &in); in.go = 0; }
        v = look(&c, deep - 1);
        if (v > best) best = v;
    }
    return best;
}
int main(void)
{
    static const unsigned M[] = { IN_UP, 0, IN_LEFT, IN_RIGHT, IN_DOWN };
    int g, d, top = 0, how[6] = { 0 };
    for (d = 0; d < 3; d++) {
        long total = 0; int levels = 0;
        for (g = 0; g < 8; g++) {
            Hopper h; long t; hopper_new(&h, d, (unsigned)(g * 77 + d + 1));
            for (t = 0; t < 30L * 60 * 12 && h.state != HP_DONE; t++) {
                Input in = { 0, 0 };
                if (h.state == HP_PLAY && !h.hop && t % 6 == 0) {
                    int i, best = -200000;
                    for (i = 0; i < 5; i++) { Hopper c = h; Input q = { M[i], 0 }; int k, v; for (k = 0; k < 6; k++) { hopper_tick(&c, &q); q.go = 0; } v = look(&c, 3); if (v > best) { best = v; in.go = M[i]; } }
                }
                hopper_tick(&h, &in); check(&h);
                if (h.ev & (EV_SQUASH | EV_SPLASH)) how[h.how]++;
            }
            total += h.score; levels += h.level; if (h.level > top) top = h.level;
        }
        printf("difficulty %d: mean score %ld, mean level %.1f\n", d, total / 8, levels / 8.);
    }
    printf("deaths: car %d water %d edge %d croc %d snake %d time %d; top level %d\n", how[0], how[1], how[2], how[3], how[4], how[5], top);
    assert(top >= 5);
    for (g = 0; g < 2000; g++) { Hopper h; long t; hopper_new(&h, g % 3, (unsigned)g); for (t = 0; t < 100000 && h.state != HP_DONE; t++) { Input in = { rand() % 4 ? 0 : 1u << rand() % 4, 0 }; hopper_tick(&h, &in); check(&h); } assert(h.state == HP_DONE); }
    { Hopper h; int i; long s = 0; hopper_new(&h, 0, 5); for (i = 0; i < 400 && h.state == HP_PLAY; i++) { Input in = { i % 12 == 0 ? IN_UP : i % 12 == 6 ? IN_DOWN : 0, 0 }; hopper_tick(&h, &in); if (h.score > s) s = h.score; } assert(s <= 10); puts("up and down scores once"); }
    return 0;
}
