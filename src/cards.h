/* A-Net Arcade -- player cards, the Hall of Fame and the sysop's settings.
 * The files are 1.x's own: data/player_*.dat, data/scores.dat, anetarcade.cfg. */
#ifndef AA_CARDS_H
#define AA_CARDS_H
#include <stdint.h>
enum { G_HOPPER, G_SWARM, G_PADDLE, G_BRIDGE, G_MANHOLE, G_MUNCHER, GAME_COUNT };   /* 0-4 are 1.x's numbers */
#define HANDLE_MAX 64
#define HALL 10
typedef struct { char id[80], handle[HANDLE_MAX + 1]; long best[GAME_COUNT]; unsigned long plays[GAME_COUNT], total; } Card;
typedef struct { char bbs[80], sysop[80], path[260]; int export_scores, speed; } Config;
typedef struct { long score, when; char handle[HANDLE_MAX + 1]; } Hall;
extern Config g_cfg;
extern Card g_card;
extern const char *const GAME_NAME[GAME_COUNT];
void cfg_load(void);
int  cfg_ask(void);                                       /* --arcade-config */
void card_load(const char *id);
int  card_save(void);
/* day 0: the Hall of Fame; yyyymmdd: that day's challenge, each player once, in data/daily.dat */
int  card_record(int game, long score, long day);         /* its place on the board, 1-HALL; 0 none */
int  hall_load(int game, Hall *h, int max, long day);
long utc_today(void);                                     /* yyyymmdd: every BBS has the same day */
int  pipe_len(const char *s);                             /* |00-|15 colors don't count */
int  pipe_put(int x, int y, const char *s, int bg);       /* on the screen; how wide it was */
void pipe_plain(char *out, unsigned n, const char *s);
#endif
