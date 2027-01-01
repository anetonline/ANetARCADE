/* A-Net Arcade -- a game put aside: one for each player and cabinet, data/saves/.
 * Taking one out removes it, so nobody goes back to the same save twice. * While one is played a backup is written now and then; when the machine stops
 * in mid-game that's the save, once it's a minute old (nobody writes it any more). */
#ifndef AA_SAVES_H
#define AA_SAVES_H
#define SAVE_VERSION 1              /* raise it when a game's struct or rules change: older saves then only keep their score */
enum { SAVE_NONE, SAVE_GOOD, SAVE_OLD };
int save_look(int game, unsigned size, long *score, int *diff);
int save_put(int game, int diff, long score, const void *state, unsigned size, int backup);
void save_begin(void);                                   /* a game begins: no backup of it yet */
int save_mine(int game);                                 /* 0: this door stood still, and another session has gone on with the game */
void save_forget(int game);                              /* the backup, once the game is over or put aside */
int save_take(int game, void *state, unsigned size);     /* 1: it's in state, and gone from the disk */
int save_drop(int game);                                 /* 1: there was one, and this node removed it */
#endif
