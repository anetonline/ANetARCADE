/* Robots play Manhole. */
#include "../src/manhole.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
static void check(const Manhole *m)
{
    int i;
    assert(m->hole >= 0 && m->hole < 4 && m->lives >= 0 && m->lives <= 9 && m->score >= 0 && m->state <= MH_DONE);
    for (i = 0; i < MH_WALKERS; i++) if (m->walker[i].on) assert(isfinite(m->walker[i].x) && m->walker[i].x > -60 && m->walker[i].x < FIELD_W + 60 && m->walker[i].y < 345);
}
/* goes where the next step is, once it has noticed: it looks every "slow" ticks */
static Input think(const Manhole *m, int slow)
{
    Input in = { 0 };
    float best = 1e9f; int i, c, h = m->hole;
    if (m->tick % slow || (slow > 1 && slow != 9 && rand() % 100 < 28)) return in;                /* people miss things */
    for (i = 0; i < MH_WALKERS; i++) if (m->walker[i].on && !m->walker[i].fell && m->walker[i].kind != MW_THIEF) for (c = 0; c < 2; c++) {
        float t = ((float)MH_HOLE_X(m->walker[i].lane, c) - m->walker[i].x) / m->walker[i].v; if (m->walker[i].teeter && fabsf(t) < 2) t = 0;
        if (t >= 0 && t < best) { best = t; h = m->walker[i].lane * 2 + c; } }
    if (best > 60) for (i = 0; i < MH_WALKERS; i++) if (m->walker[i].on && m->walker[i].kind == MW_THIEF && m->walker[i].lane == m->hole / 2) h = m->hole ^ 2;
    if (h != m->hole) { in.click = 1; in.mx = MH_HOLE_X(h / 2, h % 2); in.my = MH_LANE_Y(h / 2); }
    return in;
}
int main(void)
{
    int d, s, g, top = 0;
    for (d = 0; d < 3; d++) for (s = 0; s < 4; s++) {
        static const int SLOW[] = { 22, 15, 9, 1 }; double sc = 0, lv = 0, mi = 0;
        for (g = 0; g < 30; g++) { Manhole m; long n, since = 0; int l = 0; manhole_new(&m, d, (unsigned)(g * 31 + s)); for (n = 0; n < 30L * 60 * 40 && m.state != MH_DONE; n++) { Input in = think(&m, SLOW[s]); manhole_tick(&m, &in); check(&m); if (m.level != l) { l = m.level; since = 0; } else assert(++since < 30 * 60 * 6); } sc += (double)m.score; lv += m.level; mi += (double)n / 1800; if (m.level > top) top = m.level; }
        printf("difficulty %d, looks every %d ticks: score %.0f, level %.1f, %.1f minutes\n", d, SLOW[s], sc / 30, lv / 30, mi / 30);
        if (SLOW[s] == 1) assert(lv / 30 > 15);                        /* nobody comes who couldn't be helped */
    }
    for (g = 0; g < 2000; g++) { Manhole m; long n; manhole_new(&m, g % 3, (unsigned)g); for (n = 0; n < 400000 && m.state != MH_DONE; n++) { Input in = { 0 }; in.go = (unsigned)rand() % 4 ? 0 : (unsigned)rand() % 32; in.click = rand() % 20 == 0; in.mx = rand() % 700 - 20; in.my = rand() % 400 - 20; manhole_tick(&m, &in); check(&m); } assert(m.state == MH_DONE); }
    puts("2000 games of mashing keys: all ended properly");
    return 0;
}
