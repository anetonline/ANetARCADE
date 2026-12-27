/* A-Net Arcade -- Dot Muncher, the rules.  See muncher.h. */
#include "muncher.h"
#include "mazes.h"
#include <math.h>
#include <string.h>
#define DOOR_X 19
#define DOOR_Y 7                                    /* the street over the door */
static const int WAY[4] = { IN_UP, IN_LEFT, IN_DOWN, IN_RIGHT };
static unsigned rnd(Muncher *m, unsigned n) { m->rnd = m->rnd * 1103515245u + 12345u; return (m->rnd >> 16) % n; }
static int cap(int v, int most) { return v > most ? most : v; }
static int back(int d) { return d == IN_UP ? IN_DOWN : d == IN_DOWN ? IN_UP : d == IN_LEFT ? IN_RIGHT : d == IN_RIGHT ? IN_LEFT : 0; }
static int nx(int x, int d) { x += (d == IN_RIGHT) - (d == IN_LEFT); return x < 0 ? MU_W - 1 : x >= MU_W ? 0 : x; }
static int ny(int y, int d) { return y + (d == IN_DOWN) - (d == IN_UP); }
int muncher_wall(const Muncher *m, int x, int y) { return y < 0 || y >= MU_H || x < 0 || x >= MU_W || strchr("#-H", MAZE[m->maze][y][x]) != NULL; }
static int open_way(const Muncher *m, int x, int y, int d) { return d && !muncher_wall(m, nx(x, d), ny(y, d)); }
float muncher_px(const MuPos *p) { return (float)MU_X(p->x) + 16 * p->at * (float)((p->dir == IN_RIGHT) - (p->dir == IN_LEFT)); }
float muncher_py(const MuPos *p) { return (float)MU_X(p->y) + 16 * p->at * (float)((p->dir == IN_DOWN) - (p->dir == IN_UP)); }
static void score(Muncher *m, int n)
{
    m->score += (long)n * (m->diff + 1);
    if (m->score >= m->next_life) { m->next_life += 40000; if (m->lives < 9) m->lives++; m->ev |= UE_LIFE; }
}
static void gain(Muncher *m, int n, float x, float y) { score(m, n); m->gain = n * (m->diff + 1); m->gain_x = (int)x; m->gain_y = (int)y; m->gain_wait = TICKS; }

int muncher_step(const Muncher *m, int x, int y, int to_x, int to_y)
{
    unsigned char from[MU_H][MU_W];
    short q[MU_H * MU_W];
    int h = 0, t = 0, i;
    memset(from, 0, sizeof from);
    if (muncher_wall(m, to_x, to_y) || (x == to_x && y == to_y)) return 0;
    from[to_y][to_x] = 1; q[t++] = (short)(to_y * MU_W + to_x);       /* from there to here, so the first step is known */
    while (h < t) {
        int cx = q[h] % MU_W, cy = q[h] / MU_W; h++;
        for (i = 0; i < 4; i++) {
            int X = nx(cx, WAY[i]), Y = ny(cy, WAY[i]);
            if (muncher_wall(m, X, Y) || from[Y][X]) continue;
            from[Y][X] = 1;
            if (X == x && Y == y) return back(WAY[i]);
            q[t++] = (short)(Y * MU_W + X);
        }
    }
    return 0;
}

static void places(Muncher *m)
{
    static const int WAIT[MU_SPOOKS] = { 0, 2, 5, 8 };
    int i, out = m->level + (m->diff == EASY ? 1 : 2);         /* two or three of them at first, then all four */
    memset(&m->me, 0, sizeof m->me); m->me.x = 19; m->me.y = 13; m->me.dir = IN_LEFT; m->want = IN_LEFT; m->moving = 0; m->goal_x = -1;
    for (i = 0; i < MU_SPOOKS; i++) {
        MuSpook *g = &m->spook[i];
        memset(g, 0, sizeof *g);
        g->p.x = DOOR_X; g->p.y = DOOR_Y; g->p.dir = IN_LEFT; g->hy = i ? 3 : 0;
        g->state = i ? MG_HOUSE : MG_ROAM; g->wait = i < out ? WAIT[i] * TICKS * (4 - m->diff) / 3 : 1 << 28;
    }
    m->scare = m->chain = m->chase = m->phase = m->fast = m->ice = 0; m->phase_wait = TICKS * 6; m->snack = -1;
}
static void level(Muncher *m, int n)
{
    int x, y;
    m->rnd = m->seed + (unsigned)n * 2654435761u;       /* a daily is the same for everybody, level by level */
    m->level = n; m->feast = n % 4 == 0; m->maze = (n - 1) % MAZES; m->dots = m->eaten = m->snacks = 0; m->time = m->feast ? 45 * TICKS : 0;
    for (y = 0; y < MU_H; y++) for (x = 0; x < MU_W; x++) { char c = MAZE[m->maze][y][x]; m->dot[y][x] = c == '.' || (c == 'o' && m->feast) ? 1 : c == 'o' ? 2 : 0; m->dots += m->dot[y][x] > 0; }
    places(m); m->state = MU_READY; m->wait = TICKS * 5 / 2; m->ev |= UE_READY;
}
void muncher_new(Muncher *m, int diff, unsigned seed)
{
    memset(m, 0, sizeof *m);
    m->diff = diff; m->seed = seed; m->lives = diff == EASY ? 5 : diff == MEDIUM ? 4 : 3; m->next_life = 15000;
    level(m, 1);
}

static void eat(Muncher *m)
{
    int x = m->me.x, y = m->me.y, d = m->dot[y][x], i;
    if (d) {
        m->dot[y][x] = 0; m->dots--; m->eaten++; m->eat_x = x; m->eat_y = y; score(m, d == 2 ? 50 : 10); m->ev |= d == 2 ? UE_POWER : UE_DOT;
        if (d == 2) {
            int t = TICKS * (8 - m->diff) - cap(m->level, 16) * 9;
            m->scare = t < TICKS * 2 ? TICKS * 2 : t; m->chain = 0;
            for (i = 0; i < MU_SPOOKS; i++) { MuSpook *g = &m->spook[i]; if (g->state == MG_EYES || g->state == MG_ENTER) continue; g->scared = 1; if (g->state == MG_ROAM && g->p.at > 0) { g->p.x = nx(g->p.x, g->p.dir); g->p.y = ny(g->p.y, g->p.dir); g->p.dir = back(g->p.dir); g->p.at = 1 - g->p.at; } }
        }
        if (!m->feast && (m->eaten == 70 || m->eaten == 170) && m->snack < 0) { m->snack = m->snacks++ ? SN_CHILI + (int)rnd(m, 2) : cap((m->level - 1) / 2, SN_STAR); m->snack_wait = TICKS * 10; }
    }
    if (m->snack >= 0 && x == 19 && y == 13) {
        static const int W[SN_KINDS] = { 200, 400, 700, 1000, 2000, 300, 300 };
        gain(m, W[m->snack], (float)MU_X(19), (float)MU_X(13));
        if (m->snack == SN_CHILI) { m->fast = TICKS * 7; m->ev |= UE_CHILI; } else if (m->snack == SN_ICE) { m->ice = TICKS * 5; m->ev |= UE_ICE; } else m->ev |= UE_SNACK;
        m->snack = -1;
    }
}
static void move_me(Muncher *m, const Input *in)
{
    MuPos *p = &m->me;
    float v = .29f + .004f * (float)cap(m->level, 10) + (m->fast ? .1f : 0);
    int i;
    if (in->click) {                                        /* the open tile nearest to the click; it finds its own way */
        int x, y, best = 1 << 30;
        for (y = 0; y < MU_H; y++) for (x = 0; x < MU_W; x++) { int dx = in->mx - MU_X(x), dy = in->my - MU_X(y), d = dx * dx + dy * dy; if (!muncher_wall(m, x, y) && d < best) { best = d; m->goal_x = x; m->goal_y = y; } }
    }
    for (i = 0; i < 4; i++) if (in->go & (unsigned)WAY[i]) { m->want = WAY[i]; m->goal_x = -1; }
    if (m->goal_x < 0 && p->at > 0 && m->want == back(p->dir)) { p->x = nx(p->x, p->dir); p->y = ny(p->y, p->dir); p->dir = m->want; p->at = 1 - p->at; }
    if (p->at == 0) {
        if (m->goal_x >= 0) { int d = muncher_step(m, p->x, p->y, m->goal_x, m->goal_y); if (d) m->want = d; else m->goal_x = -1; }
        if (open_way(m, p->x, p->y, m->want)) p->dir = m->want;
        m->moving = open_way(m, p->x, p->y, p->dir);
        if (!m->moving) return;
    }
    p->at += v;
    if (p->at >= 1) {
        p->x = nx(p->x, p->dir); p->y = ny(p->y, p->dir); p->at -= 1; eat(m);
        if (m->goal_x >= 0) { int d = muncher_step(m, p->x, p->y, m->goal_x, m->goal_y); if (d) m->want = d; else m->goal_x = -1; }
        if (m->want != p->dir && open_way(m, p->x, p->y, m->want)) p->dir = m->want;
        if (!open_way(m, p->x, p->y, p->dir)) { p->at = 0; m->moving = 0; }
    }
}

static int choose(Muncher *m, int n)                        /* a crossing: which way? */
{
    static const int CORNER[MU_SPOOKS][2] = { { 37, 0 }, { 1, 0 }, { 37, 20 }, { 1, 20 } };
    MuSpook *g = &m->spook[n];
    int tx = m->me.x, ty = m->me.y, i, best = 0, far = 1 << 30, ways[4], k = 0;
    int dx = (m->me.dir == IN_RIGHT) - (m->me.dir == IN_LEFT), dy = (m->me.dir == IN_DOWN) - (m->me.dir == IN_UP);
    if (g->state == MG_EYES) return muncher_step(m, g->p.x, g->p.y, DOOR_X, DOOR_Y);
    for (i = 0; i < 4; i++) if (WAY[i] != back(g->p.dir) && open_way(m, g->p.x, g->p.y, WAY[i])) ways[k++] = WAY[i];
    if (!k) return back(g->p.dir);
    if (g->scared || (n == SPOOK_DIZZY && rnd(m, 100) < 45)) return ways[rnd(m, (unsigned)k)];
    if (!m->chase && !(n == SPOOK_GRUMP && m->dots < 40 + 5 * m->level)) { tx = CORNER[n][0]; ty = CORNER[n][1]; }      /* Grump gets no rest near the end */
    else if (n == SPOOK_SLY) { tx += 5 * dx; ty += 5 * dy; }                      /* where you're going */
    else if (n == SPOOK_SHY) { int a = g->p.x - tx, b = g->p.y - ty; if (a * a + b * b < 49) { tx = CORNER[n][0]; ty = CORNER[n][1]; } }
    for (i = 0; i < k; i++) { int a = nx(g->p.x, ways[i]) - tx, b = ny(g->p.y, ways[i]) - ty; if (a * a + b * b < far) { far = a * a + b * b; best = ways[i]; } }
    return best;
}
static void move_spook(Muncher *m, int n)
{
    MuSpook *g = &m->spook[n];
    MuPos *p = &g->p;
    int tunnel = p->y == 10 && (p->x < 4 || p->x > 34);
    float v = .162f + .0105f * (float)cap(m->level, 12) + .012f * (float)m->diff + (n == SPOOK_GRUMP && m->dots < 40 + 5 * m->level ? .02f : 0) + (m->level > 12 ? .002f * (float)cap(m->level - 12, 30) : 0);
    if (g->state == MG_EYES) v = .55f; else if (m->ice) return; else if (g->scared) v = .15f; else if (tunnel) v *= .6f;
    switch (g->state) {
    case MG_HOUSE: if (--g->wait <= 0) g->state = MG_LEAVE; break;
    case MG_LEAVE: g->hy -= .12f; if (g->hy <= 0) { g->hy = 0; g->state = MG_ROAM; p->x = DOOR_X; p->y = DOOR_Y; p->at = 0; p->dir = rnd(m, 2) ? IN_LEFT : IN_RIGHT; } break;
    case MG_ENTER: g->hy += .2f; if (g->hy >= 3) { g->hy = 3; g->state = MG_LEAVE; g->scared = 0; } break;
    default:
        p->at += v;
        if (p->at < 1) break;
        p->at -= 1; p->x = nx(p->x, p->dir); p->y = ny(p->y, p->dir);
        if (g->state == MG_EYES && p->x == DOOR_X && p->y == DOOR_Y) { g->state = MG_ENTER; p->at = 0; m->ev |= UE_BACK; break; }
        p->dir = choose(m, n);
        break;
    }
}
static void phases(Muncher *m)                              /* they hunt, and now and then they rest in their corners */
{
    int i;
    if (m->scare > 0) { if (--m->scare == 0) for (i = 0; i < MU_SPOOKS; i++) if (m->spook[i].state != MG_EYES && m->spook[i].state != MG_ENTER) m->spook[i].scared = 0; return; }
    if (m->phase >= 7 || --m->phase_wait > 0) return;
    m->phase++; m->chase = m->phase % 2; m->phase_wait = m->chase ? TICKS * (12 + 2 * cap(m->level, 9)) : TICKS * (m->phase < 4 ? 7 : 5);
    for (i = 0; i < MU_SPOOKS; i++) { MuPos *p = &m->spook[i].p; if (m->spook[i].state == MG_ROAM && p->at > 0) { p->x = nx(p->x, p->dir); p->y = ny(p->y, p->dir); p->dir = back(p->dir); p->at = 1 - p->at; } }      /* a turnabout gives the change away */
}
static void meet(Muncher *m)
{
    int i;
    for (i = 0; i < MU_SPOOKS; i++) {
        MuSpook *g = &m->spook[i];
        if (g->state != MG_ROAM || fabsf(muncher_px(&g->p) - muncher_px(&m->me)) > 11 || fabsf(muncher_py(&g->p) - muncher_py(&m->me)) > 11) continue;
        if (g->scared) { g->state = MG_EYES; g->scared = 0; gain(m, 200 << cap(m->chain++, 3), muncher_px(&g->p), muncher_py(&g->p)); m->ev |= UE_SPOOK; }
        else if (!m->ice) { m->state = MU_CAUGHT; m->wait = TICKS * 2; m->lives--; m->ev |= UE_CAUGHT; return; }
    }
}

void muncher_tick(Muncher *m, const Input *in)
{
    int i;
    m->ev = 0;
    if (m->state == MU_DONE) return;
    m->tick++;
    if (m->gain_wait) m->gain_wait--;
    for (i = 0; i < 4 && m->state == MU_READY; i++) if (in->go & (unsigned)WAY[i]) m->want = WAY[i];
    if (m->state == MU_READY && --m->wait <= 0) m->state = MU_PLAY;
    if (m->state == MU_PLAY) {
        if (m->fast) m->fast--;
        if (m->ice) m->ice--;
        if (m->snack >= 0 && --m->snack_wait <= 0) m->snack = -1;
        move_me(m, in);
        if (!m->feast) { phases(m); meet(m); for (i = 0; i < MU_SPOOKS && m->state == MU_PLAY; i++) move_spook(m, i); if (m->state == MU_PLAY) meet(m); }
        if (m->state == MU_PLAY && (!m->dots || (m->feast && --m->time <= 0))) { m->state = MU_CLEAR; m->wait = TICKS * 5 / 2; m->ev |= UE_LEVEL; if (m->feast && !m->dots) { m->ev |= UE_PERFECT; score(m, 5000); } }
    } else if (m->state == MU_CAUGHT && --m->wait <= 0) {
        if (m->lives <= 0) { m->state = MU_DONE; m->ev |= UE_OVER; }
        else { places(m); m->state = MU_READY; m->wait = TICKS * 3 / 2; }
    } else if (m->state == MU_CLEAR && --m->wait <= 0) level(m, m->level + 1);
}
