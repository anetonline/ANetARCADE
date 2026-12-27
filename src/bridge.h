/* A-Net Arcade -- Turtle Bridge: parcels across the river on the backs of
 * turtles, who go under when a fish swims by. */
#ifndef AA_BRIDGE_H
#define AA_BRIDGE_H
#include "game.h"
#define BR_SPOTS 7                              /* 0 the left bank, 1-5 turtles, 6 the right bank */
#define BR_X(i) (56 + (i) * 88)
#define BR_FEET 236                             /* where you stand */
#define BR_FISH 4
#define BR_DROPS 4
#define BR_PACK 3
enum { BR_READY, BR_PLAY, BR_FALLING, BR_CLEAR, BR_DONE };
enum { BT_UP, BT_LOOK, BT_UNDER, BT_RISE };
enum { BD_COCONUT, BD_MANGO, BD_BANANA, BD_MELON };
enum { BE_HOP = 1, BE_LONG = 2, BE_SPLASH = 4, BE_LOOK = 8, BE_PACK = 16, BE_SOLD = 32, BE_LEVEL = 64, BE_LIFE = 128, BE_OVER = 256, BE_STOLEN = 512, BE_BONK = 1024, BE_FRUIT = 2048, BE_HURRY = 4096, BE_READY = 8192, BE_BIRD = 16384 };
typedef struct { int state, left; } BrTurtle;
typedef struct { int on, wait, last; float x, y, v; } BrFish;                /* last: the turtle it passed */
typedef struct { int on, kind, spot, warn; float y, v; } BrDrop;
typedef struct {
    int diff, level, bonus, lives, state, wait, time, time_max;
    long score, next_life;
    int spot, from, hop, hop_max, face, duck, packs, packing;   /* hop: ticks left in the air */
    int next;                                                    /* a hop asked for in the air: -2 to 2 */
    int need, sold, last_sale, fruit;
    BrTurtle turtle[BR_SPOTS];
    BrFish fish[BR_FISH];
    BrDrop drop[BR_DROPS];
    int bird; float bird_x, bird_v; int bird_wait, bird_pack, drop_wait, safe;
    long tick;
    unsigned ev, rnd, seed;
} Bridge;
void bridge_new(Bridge *b, int diff, unsigned seed);
void bridge_tick(Bridge *b, const Input *in);
int  bridge_ok(const Bridge *b, int spot);          /* can be stood on now */
#endif
