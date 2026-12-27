/* Robots play Paddle Battle: people of different skill against the ladder, and two against each other. */
#include "../src/paddle.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
static void check(const Paddle *p)
{
    int i;
    assert(p->state <= PB_DONE && p->pts[0] <= PB_WIN && p->pts[1] <= PB_WIN && p->score >= 0 && p->gift >= -1 && p->gift < PG_KINDS);
    for (i = 0; i < 2; i++) { float h = paddle_half(&p->side[i]); assert(p->side[i].y >= h - .01f && p->side[i].y <= FIELD_H - h + .01f); }
    for (i = 0; i < PB_BALLS; i++) if (p->ball[i].on) assert(p->ball[i].x > -60 && p->ball[i].x < FIELD_W + 60 && p->ball[i].y >= 0 && p->ball[i].y <= FIELD_H && (p->state != PB_PLAY || fabsf(p->ball[i].vx) > 2));
}
/* a person: follows the ball with the mouse, a little late and a little off */
static Input person(const Paddle *p, int side, float off, float *aim, int *seen)
{
    Input in = { 0 };
    int i, b = -1; float best = 1e9f;
    for (i = 0; i < PB_BALLS; i++) if (p->ball[i].on && (side ? p->ball[i].vx > 0 : p->ball[i].vx < 0)) { float d = side ? FIELD_W - p->ball[i].x : p->ball[i].x; if (d < best) { best = d; b = i; } }
    if (p->rally != *seen) { *seen = p->rally; *aim = ((float)(rand() % 2001) / 1000.f - 1) * off; }
    in.point = 1; in.my = b < 0 ? FIELD_H / 2 : (int)(p->ball[b].y + *aim);
    return in;
}
int main(void)
{
    static const float OFF[] = { 52, 44, 36, 26 };
    int d, s, g;
    for (d = 0; d < 3; d++) for (s = 0; s < 4; s++) {
        double sc = 0, m = 0, t = 0; int top = 0;
        for (g = 0; g < 30; g++) {
            Paddle p; float aim = 0; int seen = -1; long n, since = 0; int pts = 0;
            paddle_new(&p, d, 0, (unsigned)(g * 77 + s));
            for (n = 0; n < 30L * 60 * 90 && p.state != PB_DONE; n++) { Input in = person(&p, 0, OFF[s], &aim, &seen); int q; paddle_tick(&p, &in, NULL); check(&p); q = p.match * 100 + p.pts[0] + p.pts[1]; if (q != pts) { pts = q; since = 0; } else assert(++since < 30 * 60 * 5); }
            sc += p.score; m += p.match; t += (double)n / 1800; if (p.match > top) top = p.match;
        }
        printf("difficulty %d, hand %d: mean score %.0f, beat %.1f (most %d), %.1f minutes\n", d, s, sc / 30, m / 30, top, t / 30);
    }
    { int won[2] = { 0, 0 }, again = 0;
      for (g = 0; g < 200; g++) { Paddle p; float aim[2] = { 0, 0 }; int seen[2] = { -1, -1 }; long n; paddle_new(&p, g % 3, 1, (unsigned)g);
        for (n = 0; n < 30L * 60 * 40; n++) { Input a = person(&p, 0, 40, &aim[0], &seen[0]), b = person(&p, 1, 40, &aim[1], &seen[1]); float y = (float)b.my; paddle_tick(&p, &a, &y); check(&p); assert(p.score == 0); if (p.state == PB_RESULT) { won[p.winner]++; if (p.match >= 4) break; paddle_again(&p); again++; } }
        assert(p.state == PB_RESULT); }
      printf("two players: %d - %d, %d rematches\n", won[0], won[1], again); assert(abs(won[0] - won[1]) < 120); }
    for (g = 0; g < 1000; g++) { Paddle p; long n; paddle_new(&p, g % 3, 0, (unsigned)g); for (n = 0; n < 200000 && p.state != PB_DONE; n++) { Input in = { 0 }; in.held = (unsigned)rand() % 32; in.go = (unsigned)rand() % 32; paddle_tick(&p, &in, NULL); check(&p); } assert(p.state == PB_DONE); }
    for (g = 0; g < 3; g++) { Paddle p; long n; Input in = { 0 }; paddle_new(&p, g, 0, 5); for (n = 0; n < 30 * 60 * 10 && p.state != PB_DONE; n++) paddle_tick(&p, &in, NULL); assert(p.state == PB_DONE); }
    puts("1000 games of mashing keys, and doing nothing: all ended properly");
    return 0;
}
