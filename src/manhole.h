/* A-Net Arcade -- Manhole: two streets, four holes and one cover, held up
 * from below while people walk over it. */
#ifndef AA_MANHOLE_H
#define AA_MANHOLE_H
#include "game.h"
#define MH_WALKERS 12
#define MH_LANE_Y(l) ((l) ? 280 : 112)              /* where they walk */
#define MH_HOLE_X(l, c) ((l) ? ((c) ? 470 : 230) : (c) ? 410 : 170)
enum { MW_MAN, MW_LADY, MW_KID, MW_GRANNY, MW_THIEF, MW_FIXER, MW_MAYOR, MW_KINDS };
enum { MH_READY, MH_PLAY, MH_OOPS, MH_CLEAR, MH_DONE };
enum { ME_MOVE = 1, ME_CLANK = 2, ME_FALL = 4, ME_THIEF = 8, ME_ROBBED = 16, ME_SAFE = 32, ME_PLANKS = 64, ME_LEVEL = 128, ME_LIFE = 256, ME_OVER = 512, ME_READY = 1024, ME_MAYOR = 2048, ME_PERFECT = 4096, ME_PLANKS_OUT = 8192 };
typedef struct { int on, kind, lane, fell, hat, teeter; float x, v, y, vy; } MhWalker;       /* v: its way; teeter: ticks left on the edge of an open hole; fell: ticks since it fell; hat: ticks of a wave of the hat */
typedef struct {
    int diff, level, parade, lives, state, wait, need, safe, sent, dropped;
    long score, next_life;
    int hole, from, move;                           /* lane * 2 + column; move: ticks until the cover is up there */
    int planks;                                     /* ticks that every hole is covered */
    int spawn, last_kind;
    MhWalker walker[MH_WALKERS];
    int oops;                                       /* the hole somebody fell into */
    long tick;
    unsigned ev, rnd, seed;
} Manhole;
void manhole_new(Manhole *m, int diff, unsigned seed);
void manhole_tick(Manhole *m, const Input *in);
int  manhole_covered(const Manhole *m, int hole);
int  manhole_next(const Manhole *m);                /* the hole somebody steps on soon, for the arrow; -1 none */
#endif
