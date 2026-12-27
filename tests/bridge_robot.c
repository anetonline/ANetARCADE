/* Robots play Turtle Bridge. */
#include "../src/bridge.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
static void check(const Bridge *b)
{
    assert(b->spot >= 0 && b->spot < BR_SPOTS && b->packs >= 0 && b->packs <= BR_PACK && b->lives >= 0 && b->lives <= 9 && b->score >= 0 && b->time >= 0 && b->state <= BR_DONE);
    if (b->state == BR_PLAY && !b->hop) assert(bridge_ok(b, b->spot));
}
static int safe(const Bridge *b, int s, int slow) { int i; if (s < 1 || s > 5) return 1; if (b->turtle[s].state == BT_UNDER || (b->turtle[s].state == BT_LOOK && b->turtle[s].left < 12 + slow)) return 0; for (i = 0; i < BR_DROPS; i++) if (b->drop[i].on && b->drop[i].kind == BD_COCONUT && b->drop[i].spot == s) return 0; return 1; }
static Input think(const Bridge *b, int slow, int greed)
{
    Input in = { 0 };
    int d = b->packs ? 1 : -1, i;
    if (b->tick % slow || b->hop) return in;
    if (b->bonus) { float best = -1; int to = b->spot; for (i = 0; i < BR_DROPS; i++) if (b->drop[i].on && b->drop[i].y > best && b->drop[i].y < 170) { best = b->drop[i].y; to = b->drop[i].spot; } if (to != b->spot) in.go = to > b->spot ? IN_RIGHT : IN_LEFT; return in; }
    if (b->bird && fabsf(b->bird_x - (float)BR_X(b->spot)) < 90 && b->spot > 0 && b->spot < 6) { in.go = IN_DOWN; in.held = IN_DOWN; if (safe(b, b->spot, slow)) return in; in.go = in.held = 0; }
    if (b->spot == 0 && b->packs < greed) return in;
    if (safe(b, b->spot + d, slow)) in.go = d > 0 ? IN_RIGHT : IN_LEFT;
    else if (b->face == d && b->spot + 2 * d >= 0 && b->spot + 2 * d <= 6 && safe(b, b->spot + 2 * d, slow)) in.go = IN_FIRE;
    else if (!safe(b, b->spot, slow)) in.go = d > 0 ? IN_LEFT : IN_RIGHT;
    return in;
}
int main(void)
{
    int d, s, g, top = 0;
    for (d = 0; d < 3; d++) for (s = 0; s < 3; s++) {
        static const int SLOW[] = { 13, 7, 2 }; double sc = 0, lv = 0, mi = 0;
        for (g = 0; g < 40; g++) { Bridge b; long n, since = 0; int l = 0; bridge_new(&b, d, (unsigned)(g * 31 + s)); for (n = 0; n < 30L * 60 * 90 && b.state != BR_DONE; n++) { Input in = think(&b, SLOW[s], 1 + g % 3); bridge_tick(&b, &in); check(&b); if (b.level != l) { l = b.level; since = 0; } else assert(++since < 30 * 60 * 10); } sc += (double)b.score; lv += b.level; mi += (double)n / 1800; if (b.level > top) top = b.level; }
        printf("difficulty %d, reaction %d ticks: score %.0f, level %.1f, %.1f minutes\n", d, SLOW[s], sc / 40, lv / 40, mi / 40);
    }
    printf("top level %d\n", top);
    for (g = 0; g < 2000; g++) { Bridge b; long n; bridge_new(&b, g % 3, (unsigned)g); for (n = 0; n < 400000 && b.state != BR_DONE; n++) { Input in = { 0 }; in.go = (unsigned)rand() % 4 ? 0 : (unsigned)rand() % 32; in.held = (unsigned)rand() % 32; in.click = rand() % 20 == 0; in.mx = rand() % 700 - 20; bridge_tick(&b, &in); check(&b); } assert(b.state == BR_DONE); }
    for (g = 0; g < 3; g++) { Bridge b; long n; Input in = { 0 }; bridge_new(&b, g, 3); for (n = 0; n < 30 * 60 * 10 && b.state != BR_DONE; n++) bridge_tick(&b, &in); assert(b.state == BR_DONE && b.score == 0); }
    puts("2000 games of mashing keys, and doing nothing: all ended properly");
    return 0;
}
