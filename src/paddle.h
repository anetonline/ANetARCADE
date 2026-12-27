/* A-Net Arcade -- Paddle Battle: first to 7, against a ladder of computer
 * players or a friend on another node.  Side 0 is on the left. */
#ifndef AA_PADDLE_H
#define AA_PADDLE_H
#include "game.h"
#define PB_BALLS 3
#define PB_BUMPERS 2
#define PB_WIN 7
#define PB_X 28                                 /* a paddle's middle, from its edge */
#define PB_R 7                                  /* the ball */
#define PB_BUMP 22
#define PB_NAMES 8
enum { PB_READY, PB_SERVE, PB_PLAY, PB_POINT, PB_NEXT, PB_RESULT, PB_DONE };     /* NEXT: beat the computer; RESULT: two players, over */
enum { PG_BIG, PG_SMALL, PG_MULTI, PG_FIRE, PG_KINDS };
enum { PE_HIT = 1, PE_WALL = 2, PE_POINT0 = 4, PE_POINT1 = 8, PE_BUMP = 16, PE_GIFT = 32, PE_FIRE = 64, PE_READY = 128, PE_WON0 = 256, PE_WON1 = 512, PE_SERVE = 1024 };
typedef struct { float y, v; int size, left, fire; } PbSide;        /* size: 0 small, 1, 2 big, for left ticks; fire: the next hit burns */
typedef struct { int on, fire; float x, y, vx, vy, sp; } PbBall;    /* sp: its speed when it isn't on fire */
typedef struct {
    int diff, two, match, arena, state, wait, pts[2], last, serve, rally, winner, score, shutouts;
    PbSide side[2];
    PbBall ball[PB_BALLS];
    int gift, gift_wait; float gx, gy;          /* gift: -1 none, else PG_*; wait: until it comes, or goes */
    int bumpers; float by[PB_BUMPERS], bx;
    float aim; int aimed;                       /* the computer */
    int tick;
    unsigned ev, rnd, seed;
} Paddle;
extern const char *const PB_NAME[PB_NAMES];
void  paddle_new(Paddle *p, int diff, int two, unsigned seed);
void  paddle_again(Paddle *p);                                      /* two players: a rematch, in the next arena */
void  paddle_move(PbSide *s, const Input *in);
void  paddle_tick(Paddle *p, const Input *in, const float *other);  /* other: where the second player's paddle wants to be; NULL, the computer plays */
float paddle_half(const PbSide *s);
#endif
