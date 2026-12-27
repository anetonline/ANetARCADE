/* A-Net Arcade -- Hopper: four lanes of traffic, four of river, five homes. */
#ifndef AA_HOPPER_H
#define AA_HOPPER_H
#include "game.h"
#define HP_LANES 11             /* 0 homes, 1-4 river, 5 bank, 6-9 road, 10 start */
#define HP_LANE_H 32
#define HP_FROG 32              /* a frog is one lane square */
#define HP_HOMES 5
#define HP_MAX 6                /* things in a lane */
#define HP_HOP 4                /* ticks a hop takes */
#define HP_HOME_X(i) (48 + (i) * 128)
enum { HP_CAR, HP_TAXI, HP_RACER, HP_TRUCK, HP_LOG, HP_TURTLES, HP_CROC };
enum { HP_PLAY, HP_DYING, HP_CLEARED, HP_DONE };
enum { HP_BY_CAR, HP_BY_WATER, HP_BY_EDGE, HP_BY_CROC, HP_BY_SNAKE, HP_BY_TIME };
typedef struct { int kind, x, w; int diver; } HpThing;       /* x in 1/16 units */
typedef struct { int n, v, span; HpThing t[HP_MAX]; } HpLane; /* v: 1/16 units a tick, + is right */
typedef struct {
    int diff, level, lives, state, wait, how;
    long score, next_life;
    HpLane lane[HP_LANES];
    int x, y, from_x, from_y, hop, face;       /* the frog: x in 1/16 units, y a lane; hop: ticks left */
    int best_y, time, time_max;                /* time in ticks */
    int home[HP_HOMES], homes;
    int fly, fly_t, croc, croc_t;              /* a home with a fly, or a crocodile, in it; -1 none */
    int snake, snake_x, snake_v;
    int friend_lane, friend_log, carrying;     /* a lost froglet on a log; lane 0: none */
    long tick;
    unsigned ev, rnd, seed;
} Hopper;
void hopper_new(Hopper *h, int diff, unsigned seed);
void hopper_tick(Hopper *h, const Input *in);
int  hopper_under(const Hopper *h, const HpThing *t);   /* turtles: 0 up, 1 going down, 2 under */
int  hopper_mult(const Hopper *h);
#endif
