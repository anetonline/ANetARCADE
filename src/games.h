/* A-Net Arcade -- each game: how it's started, stepped and drawn. */
#ifndef AA_GAMES_H
#define AA_GAMES_H
#include "game.h"
typedef struct {
    int picture, music, repeat;                 /* repeat: ticks between steps while a direction is held, 0: one step a press */
    int mouse, glide;                           /* mouse: 1 clicks alone, 2 it steers; glide: these directions keep going after a press where the terminal can't say a key was let go */
    const char *const *help;                    /* lines, up to a NULL */
    void (*start)(int difficulty, unsigned seed);
    void (*tick)(const Input *in);              /* and its sounds */
    void (*draw)(void);                         /* between st_begin and st_end; the text rows too */
    void (*over)(void);                         /* after st_end: banners */
    int  (*done)(void);
    long (*score)(void);
    void (*click)(Input *in);                   /* turns a click into a move; NULL: tick() looks at it itself */
    void (*waiting)(void);                      /* now and then while it's paused */
    void *state; unsigned size;                 /* all of a game under way, no pointers in it: what a save is */
} Game;
extern const Game GAME_HOPPER, GAME_SWARM, GAME_PADDLE, GAME_BRIDGE, GAME_MANHOLE, GAME_MUNCHER;
#endif
