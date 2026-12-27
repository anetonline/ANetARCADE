/* Robots play Dot Muncher. */
#include "../src/muncher.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
static void check(const Muncher *m)
{
    int i, x, y, n = 0;
    assert(!muncher_wall(m, m->me.x, m->me.y) && m->me.at >= 0 && m->me.at < 1 && m->lives >= 0 && m->lives <= 9 && m->state <= MU_DONE && m->score >= 0);
    for (i = 0; i < MU_SPOOKS; i++) { const MuSpook *g = &m->spook[i]; assert(!muncher_wall(m, g->p.x, g->p.y) && g->p.at >= 0 && g->p.at <= 1 && g->hy >= 0 && g->hy <= 3.3f); }
    for (y = 0; y < MU_H; y++) for (x = 0; x < MU_W; x++) n += m->dot[y][x] > 0;
    assert(n == m->dots);
}
/* looks around every "slow" ticks: to the nearest dot by streets where it gets to every corner before a spook does */
static const int D[4] = { IN_UP, IN_LEFT, IN_DOWN, IN_RIGHT };
static int gox(int x, int d) { x += (d == IN_RIGHT) - (d == IN_LEFT); return x < 0 ? MU_W - 1 : x >= MU_W ? 0 : x; }
static int goy(int y, int d) { return y + (d == IN_DOWN) - (d == IN_UP); }
static Input think(const Muncher *m, int slow, int care)
{
    static long ate; static int left; unsigned char no[MU_H][MU_W] = { { 0 } }; static short dist[MU_H][MU_W], when[MU_H][MU_W], q[MU_H * MU_W + 8]; static unsigned char first[MU_H][MU_W];
    Input in = { 0 }; int h = 0, t = 0, i, x, y, best = 0, flee = 0; float score = -1e9f, room = -1e9f;
    static int last; int sx = m->me.x, sy = m->me.y;
    if (m->dots != left || m->tick < ate) { left = m->dots; ate = m->tick; }
    if (m->tick - ate > 20 * TICKS) care = -((int)(m->tick - ate) / (20 * TICKS));       /* hungry: braver */
    if (m->me.at > 0) { sx = gox(sx, m->me.dir); sy = goy(sy, m->me.dir); }       /* from the corner it's coming to */
    if (m->tick % slow || (last == sx * 100 + sy && m->moving)) return in;      /* it has made up its mind until the next corner */
    last = sx * 100 + sy;
    if (m->tick - ate > 15 * TICKS && rand() % 3 == 0) { in.go = (unsigned)D[rand() % 4]; return in; }        /* going around in circles: something else */
    for (y = 0; y < MU_H; y++) for (x = 0; x < MU_W; x++) { dist[y][x] = -1; when[y][x] = 999; }
    for (i = 0; i < MU_SPOOKS; i++) if (!m->feast && (m->spook[i].state == MG_ROAM || m->spook[i].state == MG_LEAVE) && !m->spook[i].scared && m->ice < 20) { const MuPos *p = &m->spook[i].p; x = gox(p->x, p->dir); y = goy(p->y, p->dir); if (muncher_wall(m, x, y)) { x = p->x; y = p->y; } if (when[y][x]) { when[y][x] = 0; no[y][x] = (unsigned char)(p->dir == IN_UP ? IN_DOWN : p->dir == IN_DOWN ? IN_UP : p->dir == IN_LEFT ? IN_RIGHT : IN_LEFT); q[t++] = (short)(y * MU_W + x); } }
    while (h < t) { x = q[h] % MU_W; y = q[h] / MU_W; h++; for (i = 0; i < 4; i++) { int X = gox(x, D[i]), Y = goy(y, D[i]); if (!muncher_wall(m, X, Y) && !(no[y][x] == D[i] && !when[y][x]) && when[Y][X] > when[y][x] + 1) { when[Y][X] = (short)(when[y][x] + 1); q[t++] = (short)(Y * MU_W + X); } } }
    h = t = 0; dist[sy][sx] = 0; first[sy][sx] = 0; q[t++] = (short)(sy * MU_W + sx);
    while (h < t) {
        x = q[h] % MU_W; y = q[h] / MU_W; h++;
        if (dist[y][x]) {
            float s = -(float)dist[y][x], r = (float)(when[y][x] - dist[y][x]);
            if (when[y][x] - dist[y][x] < care) { if (dist[y][x] < 3) { if (r - 100 > room) { room = r - 100; flee = first[y][x]; } } continue; }
            if (r > room) { room = r; flee = first[y][x]; }
            if (m->snack >= 0 && x == 19 && y == 13 && s + 15 > score && when[y][x] - dist[y][x] > care) { score = s + 15; best = first[y][x]; }
            if (m->dot[y][x] && when[y][x] - dist[y][x] > care + 2) { if (m->dot[y][x] == 2) s += when[sy][sx] > 12 ? -20 : 10; if (s > score) { score = s; best = first[y][x]; } }
        }
        for (i = 0; i < 4; i++) { int X = gox(x, D[i]), Y = goy(y, D[i]); if (muncher_wall(m, X, Y) || dist[Y][X] >= 0) continue; dist[Y][X] = (short)(dist[y][x] + 1); first[Y][X] = (unsigned char)(dist[y][x] ? first[y][x] : D[i]); q[t++] = (short)(Y * MU_W + X); }
    }
    in.go = (unsigned)(best ? best : flee); return in;
}
int main(void)
{
    int d, s, g, top = 0; long spooks = 0, snacks = 0, perfect = 0;
    for (d = 0; d < 3; d++) for (s = 0; s < 3; s++) {
        static const int SLOW[] = { 8, 4, 1 }; double sc = 0, lv = 0, mi = 0;
        for (g = 0; g < 20; g++) { Muncher m; long n, since = 0; int l = 0; muncher_new(&m, d, (unsigned)(g * 31 + s)); for (n = 0; n < 30L * 60 * 60 && m.state != MU_DONE; n++) { Input in = think(&m, SLOW[s], 2); muncher_tick(&m, &in); check(&m); spooks += !!(m.ev & UE_SPOOK); snacks += !!(m.ev & (UE_SNACK | UE_CHILI | UE_ICE)); perfect += !!(m.ev & UE_PERFECT); if (m.level != l) { l = m.level; since = 0; } else if (++since > 30 * 60 * 20) { printf("stuck: level %d, %d dots\n", m.level, m.dots); break; } } sc += (double)m.score; lv += m.level; mi += (double)n / 1800; if (m.level > top) top = m.level; }
        printf("difficulty %d, looks every %d ticks: score %.0f, level %.1f, %.1f minutes\n", d, SLOW[s], sc / 20, lv / 20, mi / 20);
    }
    printf("top level %d, spooks eaten %ld, snacks %ld, perfect feasts %ld\n", top, spooks, snacks, perfect);
    fflush(stdout); assert(top >= 4 && spooks && snacks);
    for (g = 0; g < 600; g++) { Muncher m; long n; muncher_new(&m, g % 3, (unsigned)g); for (n = 0; n < 600000 && m.state != MU_DONE; n++) { Input in = { 0 }; in.go = (unsigned)rand() % 6 ? 0 : 1u << rand() % 5; in.click = rand() % 40 == 0; in.mx = rand() % 700 - 20; in.my = rand() % 400 - 20; muncher_tick(&m, &in); if (n % 7 == 0) check(&m); } assert(m.state == MU_DONE); }
    { Muncher m; long n; int l; Input in = { 0 }; muncher_new(&m, 0, 1); for (l = 0; l < 4; l++) { int x, y; for (y = 0; y < MU_H; y++) for (x = 0; x < MU_W; x++) if (m.dot[y][x] && (x != 19 || y != 13)) assert(muncher_step(&m, 19, 13, x, y)); m.dots = 1; for (n = 0; n < 9000 && m.level == l + 1; n++) { m.state = m.state == MU_CAUGHT ? MU_PLAY : m.state; m.lives = 5; if (m.dots == 1 && m.state == MU_PLAY) { m.dots = 0; } muncher_tick(&m, &in); } } }
    puts("600 games of mashing keys: all ended properly; every dot in every maze can be reached");
    return 0;
}
