/* A-Net Arcade -- what every game in the arcade has in common.
 *
 * A game is rules alone: it is stepped TICKS times a second whatever the
 * caller types, on a field of 640 x 352 units (a character cell is 8 x 16),
 * and reports what happened as events, for the sounds.  Drawing is apart. */
#ifndef AA_GAME_H
#define AA_GAME_H
#define TICKS   30
#define FIELD_W 640
#define FIELD_H 352
enum { EASY, MEDIUM, HARD };
/* go: a direction pressed since the last tick (one step); held: down now */
enum { IN_UP = 1, IN_DOWN = 2, IN_LEFT = 4, IN_RIGHT = 8, IN_FIRE = 16 };
/* click: the mouse was pressed at (mx, my), in field units */
typedef struct { unsigned go, held; int click, mx, my; int point; } Input;       /* point: the mouse is in charge, and is at (mx, my) */
enum { EV_HOP = 1, EV_SQUASH = 2, EV_SPLASH = 4, EV_HOME = 8, EV_LEVEL = 16, EV_BONUS = 32,
       EV_LIFE = 64, EV_HURRY = 128, EV_OVER = 256, EV_FRIEND = 512,
       EV_SHOT = 1024, EV_POP = 2048, EV_DENT = 4096, EV_DIVE = 8192, EV_CATCH = 16384, EV_CRASH = 32768, EV_READY = 65536 };
#endif
