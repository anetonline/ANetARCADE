/* Robots play Star Swarm: one dodges and aims, one mashes keys. */
#include "../src/swarm.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
static void check(const Swarm *s)
{
    int i;
    assert(s->lives >= 0 && s->lives <= 9 && s->score >= 0 && s->x >= 0 && s->x <= FIELD_W && s->state <= SW_DONE);
    for (i = 0; i < SW_MAX; i++) assert(s->foe[i].state == SW_GONE || (isfinite(s->foe[i].x) && isfinite(s->foe[i].y) && fabsf(s->foe[i].x) < 2000 && fabsf(s->foe[i].y) < 2000));
}
static Input think(const Swarm *s)
{
    Input in = { 0 };
    float best = 1e9f, want = s->x; int i, x;
    in.held = IN_FIRE;
    for (i = 0; i < SW_MAX; i++) if (s->foe[i].state >= SW_ENTER && fabsf(s->foe[i].x - s->x) + (s->foe[i].y < 0 ? 200 : 0) < best) { best = fabsf(s->foe[i].x - s->x); want = s->foe[i].x; }
    best = 1e9f;
    for (x = -10; x <= 10; x++) {                      /* where is it safest to stand in a moment? */
        float X = s->x + (float)x * 14, c = fabsf(X - want) * .12f + fabsf((float)x) * .1f;
        if (X < 20 || X > FIELD_W - 20) continue;
        for (i = 0; i < SW_BOMBS; i++) if (s->bomb[i].on) { float t = (SW_SHIP_Y - s->bomb[i].y) / s->bomb[i].vy, d = fabsf(s->bomb[i].x + s->bomb[i].vx * t - X); if (t > -3 && t < 25 && d < 26) c += 400 - d * 5; }
        for (i = 0; i < SW_MAX; i++) if (s->foe[i].state >= SW_ENTER && s->foe[i].y > 200 && fabsf(s->foe[i].x - X) < 50) c += 500 - 8 * fabsf(s->foe[i].x - X);
        if (c < best) { best = c; in.mx = (int)X; }
    }
    in.point = 1;
    return in;
}
int main(void)
{
    int d, g, top = 0, perfect = 0; long caps = 0;
    for (d = 0; d < 3; d++) {
        long total = 0, ticks = 0; int waves = 0;
        for (g = 0; g < 20; g++) {
            Swarm s; long t; int w = 0, since = 0; swarm_new(&s, d, (unsigned)(g * 91 + d));
            for (t = 0; t < 30L * 60 * 30 && s.state != SW_DONE; t++) {
                Input in = think(&s); swarm_tick(&s, &in); check(&s); if (s.ev & EV_CATCH) caps++; if (s.ev & EV_BONUS) perfect++;
                if (s.wave != w) { w = s.wave; since = 0; } else assert(++since < 30 * 60 * 8);       /* no wave hangs */
            }
            total += s.score; waves += s.wave; ticks += t; if (s.wave > top) top = s.wave;
        }
        printf("difficulty %d: mean score %ld, mean wave %.1f, %.1f minutes\n", d, total / 20, waves / 20., ticks / 20. / 1800);
    }
    fflush(stdout); printf("top wave %d, capsules %ld, perfect bonus waves %d\n", top, caps, perfect);
    assert(top >= 6 && caps > 10);
    for (g = 0; g < 1500; g++) { Swarm s; long t; swarm_new(&s, g % 3, (unsigned)g); for (t = 0; t < 200000 && s.state != SW_DONE; t++) { Input in = { 0 }; in.held = (unsigned)rand() % 32; in.go = (unsigned)rand() % 32; swarm_tick(&s, &in); check(&s); } assert(s.state == SW_DONE); }
    for (g = 0; g < 60; g++) { Swarm s; long t; swarm_new(&s, g % 3, (unsigned)g); s.x = g & 4 ? 0 : g & 8 ? FIELD_W : 320;      /* standing still is never safe */
        for (t = 0; t < 30L * 60 * 6 && s.state != SW_DONE; t++) { Input in = { 0 }; if (g & 4 || g & 8) in.held = g & 4 ? IN_LEFT : IN_RIGHT; swarm_tick(&s, &in); check(&s); } if (s.state != SW_DONE) printf("still alive: game %d, wave %d, lives %d\n", g, s.wave, s.lives); assert(s.state == SW_DONE); }
    puts("1500 games of mashing keys: all ended properly");
    return 0;
}
