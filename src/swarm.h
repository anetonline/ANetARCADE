/* A-Net Arcade -- Star Swarm: squadrons fly in, form up, and dive. */
#ifndef AA_SWARM_H
#define AA_SWARM_H
#include "game.h"
#define SW_MAX 40
#define SW_SHOTS 8
#define SW_BOMBS 12
#define SW_SHIP_Y 312
enum { SW_DRONE, SW_WASP, SW_CHIEF, SW_KINDS };
enum { SW_GONE, SW_WAIT, SW_ENTER, SW_JOIN, SW_SIT, SW_DIVING };
enum { SW_READY, SW_PLAY, SW_DOWN, SW_CLEAR, SW_DONE };
enum { CAP_TWIN, CAP_SHIELD, CAP_RAPID, CAP_KINDS };
typedef struct { int kind, state, hp, wait, path, mirror, col, row, leg, boom; float x, y, t, a, tx, ty; } SwFoe;     /* a: the way it flies, radians, 0 right; boom: ticks of the explosion left */
typedef struct { int on; float x, y, vx, vy; } SwShot;
typedef struct {
    int diff, wave, bonus, lives, state, wait;
    long score, next_life;
    float x;
    int cool, twin, shield, rapid, safe;            /* rapid, safe: ticks left */
    int hits, last_hits, perfect;                   /* a bonus wave */
    SwFoe foe[SW_MAX];
    SwShot shot[SW_SHOTS], bomb[SW_BOMBS], cap;
    int cap_kind, dive_wait;
    float sway;
    long tick, began;                               /* began: this wave */
    unsigned ev, rnd, seed;
} Swarm;
void swarm_new(Swarm *s, int diff, unsigned seed);
void swarm_tick(Swarm *s, const Input *in);
int  swarm_left(const Swarm *s);
#endif
