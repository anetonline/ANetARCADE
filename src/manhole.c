/* A-Net Arcade -- Manhole, the rules.  See manhole.h. */
#include "manhole.h"
#include <math.h>
#include <string.h>
static unsigned rnd(Manhole *m, unsigned n) { m->rnd = m->rnd * 1103515245u + 12345u; return (m->rnd >> 16) % n; }
static int cap(int v, int most) { return v > most ? most : v; }
static void score(Manhole *m, int n)
{
    m->score += (long)n * (m->diff + 1);
    if (m->score >= m->next_life) { m->next_life += 40000; if (m->lives < 9) m->lives++; m->ev |= ME_LIFE; }
}
int manhole_covered(const Manhole *m, int h) { return m->planks > 0 || (m->hole == h && !m->move); }

static void level(Manhole *m, int n)
{
    m->rnd = m->seed + (unsigned)n * 2654435761u;       /* a daily is the same for everybody, level by level */
    m->level = n; m->parade = n % 4 == 0; m->safe = m->sent = m->dropped = 0; m->need = m->parade ? 16 + n : cap(6 + 2 * n, 30);
    memset(m->walker, 0, sizeof m->walker); m->planks = 0; m->spawn = 10; m->state = MH_READY; m->wait = TICKS * 2; m->ev |= ME_READY;
}
void manhole_new(Manhole *m, int diff, unsigned seed)
{
    memset(m, 0, sizeof *m);
    m->diff = diff; m->seed = seed; m->lives = diff == EASY ? 5 : diff == MEDIUM ? 4 : 3; m->next_life = 15000;
    level(m, 1);
}

/* ticks until it steps on column c of its street; negative: it's past */
static float until(const MhWalker *w, int c) { return ((float)MH_HOLE_X(w->lane, c) - w->x) / w->v; }
/* There is one cover: nobody comes who couldn't be helped.  The steps on two
 * different holes are always far enough apart to get from one to the other. */
static int fits(const Manhole *m, const MhWalker *n)
{
    float gap = 62 - 3.3f * (float)cap(m->level, 13) - 4 * (float)m->diff - (m->parade ? 6 : 0);
    int i, a, b;
    if (m->level > 13) gap -= .6f * (float)(m->level - 13);
    if (gap < 6) gap = 6;
    for (i = 0; i < MH_WALKERS; i++) {
        const MhWalker *w = &m->walker[i];
        if (!w->on || w->fell) continue;
        for (a = 0; a < 2; a++) for (b = 0; b < 2; b++) {
            float ta = until(n, a), tb = until(w, b);
            int same = n->lane == w->lane && a == b, thief = (n->kind == MW_THIEF) + (w->kind == MW_THIEF);
            if (tb < -2 || thief == 2) continue;
            if (thief ? same && fabsf(ta - tb) < gap * .8f : !same && fabsf(ta - tb) < gap) return 0;
        }
    }
    return 1;
}
int manhole_next(const Manhole *m)
{
    float best = 60;
    int i, c, h = -1;
    for (i = 0; i < MH_WALKERS; i++) if (m->walker[i].on && !m->walker[i].fell && m->walker[i].kind != MW_THIEF) for (c = 0; c < 2; c++) {
        float t = until(&m->walker[i], c);
        if (m->walker[i].teeter && fabsf(t) < 2) t = 0;
        if (t >= 0 && t < best) { best = t; h = m->walker[i].lane * 2 + c; }
    }
    return h;
}
static void spawn(Manhole *m)
{
    static const float PACE[MW_KINDS] = { 1, 1.1f, 1.7f, .72f, 1.35f, 1, .85f };
    int i, active = 0, k;
    MhWalker n;
    if (m->spawn > 0) { m->spawn--; return; }
    for (i = 0; i < MH_WALKERS; i++) if (m->walker[i].on) active++;
    if (m->parade ? m->sent >= m->need : active >= cap(1 + m->level / 2 + m->diff, MH_WALKERS - 2)) return;
    memset(&n, 0, sizeof n);
    k = (int)rnd(m, 100);
    n.kind = m->parade ? (m->sent % 2 ? MW_KID : MW_MAN) : k < 30 ? MW_MAN : k < 56 ? MW_LADY : k < 70 ? MW_KID : k < 82 ? MW_GRANNY : k < 91 ? MW_THIEF : k < 96 ? MW_FIXER : MW_MAYOR;
    if (n.kind == MW_THIEF && m->level < 2) n.kind = MW_MAN;
    if (n.kind >= MW_THIEF && n.kind == m->last_kind) n.kind = MW_LADY;
    if (n.kind == MW_FIXER && m->planks) n.kind = MW_MAN;
    n.on = 1; n.lane = (int)rnd(m, 2);
    n.v = (1.35f + .16f * (float)cap(m->level, 12) + .12f * (float)(cap(m->level, 40) - cap(m->level, 12)) + .3f * (float)m->diff) * PACE[n.kind] * (.92f + (float)rnd(m, 17) / 100);
    if (rnd(m, 2)) n.x = -20; else { n.x = FIELD_W + 20; n.v = -n.v; }
    n.y = (float)MH_LANE_Y(n.lane);
    if (!fits(m, &n)) return;                              /* another try next tick */
    for (i = 0; i < MH_WALKERS; i++) if (!m->walker[i].on) { m->walker[i] = n; break; }
    m->last_kind = n.kind; m->sent++;
    m->spawn = m->parade ? 4 : 66 - cap(m->level, 14) * 4 - m->diff * 4 + (int)rnd(m, 24);
}

static void walk(Manhole *m, MhWalker *w)
{
    static const short WORTH[MW_KINDS] = { 50, 50, 80, 60, 0, 100, 500 };
    float was = w->x;
    int c, lv = cap(m->level, 10);
    if (w->fell) { w->fell++; w->vy += 1.1f; w->y += w->vy; if (w->y > (float)MH_LANE_Y(w->lane) + 58) { w->y = (float)MH_LANE_Y(w->lane) + 58; w->vy = 0; } if (w->fell > TICKS) w->on = 0; return; }
    if (w->hat) w->hat--;
    if (w->teeter) {                                       /* a cover in the last moment still counts */
        for (c = 0; c < 2; c++) if (fabsf(w->x - (float)MH_HOLE_X(w->lane, c)) < 1) {
            if (manhole_covered(m, w->lane * 2 + c)) { w->teeter = 0; w->hat = 10; m->ev |= ME_CLANK; score(m, 10 * lv); w->x += w->v > 0 ? 1.01f : -1.01f; return; }
            if (--w->teeter) return;
            w->fell = 1; w->vy = 1; w->v = w->v > 0 ? .01f : -.01f;
            m->ev |= ME_FALL; m->oops = w->lane * 2 + c; m->dropped++;
            if (!m->parade) { m->lives--; m->state = MH_OOPS; m->wait = TICKS * 3 / 2; }
        }
        return;
    }
    w->x += w->v;
    for (c = 0; c < 2; c++) {
        float h = (float)MH_HOLE_X(w->lane, c);
        if ((was < h) == (w->x < h)) continue;
        if (manhole_covered(m, w->lane * 2 + c)) { w->hat = 10; m->ev |= ME_CLANK; if (w->kind != MW_THIEF) score(m, 10 * lv); continue; }
        w->x = h;
        if (w->kind != MW_THIEF) { w->teeter = 9 - 2 * m->diff - (m->level > 8); return; }
        w->fell = 1; w->vy = 1; w->v = w->v > 0 ? .01f : -.01f;
        m->ev |= ME_THIEF; score(m, 200 * lv); m->safe++;
        return;
    }
    if (w->x > -24 && w->x < FIELD_W + 24) return;
    w->on = 0;
    if (w->kind == MW_THIEF) { if (!m->planks) { long loss = 100L * lv * (m->diff + 1); m->score = m->score > loss ? m->score - loss : 0; m->ev |= ME_ROBBED; } return; }
    m->safe++; score(m, WORTH[w->kind] * lv); m->ev |= ME_SAFE;
    if (w->kind == MW_FIXER) { m->planks = TICKS * 8; m->ev |= ME_PLANKS; }
    if (w->kind == MW_MAYOR) m->ev |= ME_MAYOR;
}

static void control(Manhole *m, const Input *in)
{
    int to = m->hole, i;
    if (in->click) {
        float best = 1e9f;
        for (i = 0; i < 4; i++) { float dx = (float)(in->mx - MH_HOLE_X(i / 2, i % 2)), dy = (float)(in->my - MH_LANE_Y(i / 2)) * 1.4f, d = dx * dx + dy * dy; if (d < best) { best = d; to = i; } }
    }
    else if (in->go & IN_UP) to &= 1;
    else if (in->go & IN_DOWN) to |= 2;
    else if (in->go & IN_LEFT) to &= 2;
    else if (in->go & IN_RIGHT) to |= 1;
    if (to != m->hole) { m->from = m->hole; m->hole = to; m->move = 3; m->ev |= ME_MOVE; }
}

void manhole_tick(Manhole *m, const Input *in)
{
    int i, n = 0;
    m->ev = 0;
    if (m->state == MH_DONE) return;
    m->tick++;
    control(m, in);
    if (m->move) m->move--;
    if (m->planks && m->state == MH_PLAY && --m->planks == 0) m->ev |= ME_PLANKS_OUT;
    if (m->state == MH_READY && --m->wait <= 0) m->state = MH_PLAY;
    if (m->state == MH_PLAY) spawn(m);
    for (i = 0; i < MH_WALKERS; i++) if (m->walker[i].on) {
        if (m->state == MH_PLAY || m->walker[i].fell) walk(m, &m->walker[i]);
        n += m->walker[i].on;
    }
    if (m->state == MH_PLAY && (m->parade ? m->sent >= m->need && !n : m->safe >= m->need)) {
        m->state = MH_CLEAR; m->wait = TICKS * 5 / 2; m->ev |= ME_LEVEL;
        if (!m->parade) score(m, 500 * cap(m->level, 10));
        else if (!m->dropped) { m->ev |= ME_PERFECT; score(m, 5000); }
    } else if (m->state == MH_OOPS && --m->wait <= 0) {
        if (m->lives <= 0) { m->state = MH_DONE; m->ev |= ME_OVER; }
        else { memset(m->walker, 0, sizeof m->walker); m->spawn = 10; m->state = MH_PLAY; }
    } else if (m->state == MH_CLEAR && --m->wait <= 0) level(m, m->level + 1);
}
