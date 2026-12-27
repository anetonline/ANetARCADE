/* A-Net Arcade -- Dot Muncher: eat every dot, four spooks after you. */
#ifndef AA_MUNCHER_H
#define AA_MUNCHER_H
#include "game.h"
#define MU_W 39
#define MU_H 21
#define MU_X(t) (16 + 16 * (t))                     /* the middle of a tile */
#define MU_SPOOKS 4
enum { MU_READY, MU_PLAY, MU_CAUGHT, MU_CLEAR, MU_DONE };
enum { MG_HOUSE, MG_LEAVE, MG_ROAM, MG_EYES, MG_ENTER };
enum { SPOOK_GRUMP, SPOOK_SLY, SPOOK_DIZZY, SPOOK_SHY };
enum { SN_CHERRY, SN_BERRY, SN_ORANGE, SN_MELON, SN_STAR, SN_CHILI, SN_ICE, SN_KINDS };      /* chili: faster; ice: they freeze */
enum { UE_DOT = 1, UE_POWER = 2, UE_SPOOK = 4, UE_CAUGHT = 8, UE_SNACK = 16, UE_LEVEL = 32, UE_LIFE = 64, UE_OVER = 128, UE_READY = 256, UE_PERFECT = 512, UE_CHILI = 1024, UE_ICE = 2048, UE_BACK = 4096 };
typedef struct { int x, y, dir; float at; } MuPos;                   /* from tile x, y toward the next one that way; at: how far, 0 to 1 */
typedef struct { MuPos p; int state, wait, scared; float hy; } MuSpook;      /* hy: rows below the street, in the house */
typedef struct {
    int diff, level, maze, feast, lives, state, wait, time;           /* feast: a round without spooks, against the clock */
    long score, next_life;
    unsigned char dot[MU_H][MU_W];                                    /* 1 a dot, 2 a power dot */
    int dots, eaten, eat_x, eat_y;                                    /* the last one eaten */
    MuPos me; int want, moving, goal_x, goal_y;                       /* goal: where the mouse sent you, -1 none */
    MuSpook spook[MU_SPOOKS];
    int scare, chain, chase, phase, phase_wait;
    int snack, snack_wait, snacks, gain, gain_x, gain_y, gain_wait;    /* gain: points shown for a moment */
    int fast, ice, crawl;
    long tick;
    unsigned ev, rnd, seed;
} Muncher;
void  muncher_new(Muncher *m, int diff, unsigned seed);
void  muncher_tick(Muncher *m, const Input *in);
int   muncher_wall(const Muncher *m, int x, int y);
float muncher_px(const MuPos *p);
float muncher_py(const MuPos *p);
int   muncher_step(const Muncher *m, int x, int y, int to_x, int to_y);     /* the way there from here, 0 there or nowhere */
#endif
