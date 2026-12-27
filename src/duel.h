/* A-Net Arcade -- two nodes of one BBS in one game.  Each side writes its own
 * small file in data/ and reads the other's: no ports, no services.  The host
 * plays the rules and sends the whole game; the guest sends its paddle. */
#ifndef AA_DUEL_H
#define AA_DUEL_H
#define DUEL_TABLES 8
#define DUEL_DATA 600
enum { DUEL_PAUSED = 1, DUEL_LEFT = 2, DUEL_AGAIN = 4 };
void        duel_look(void);                        /* now and then in the menus: who is waiting? */
const char *duel_waiting(int table);                /* the name of who waits there, NULL for nobody */
int         duel_open(const char *name);            /* wait at a table; 0: none is free */
int         duel_join(int table, const char *name); /* 0: too late */
int         duel_met(void);                         /* the host: a friend has come (keep calling duel_send) */
void        duel_send(int flags, const void *data, int len);
int         duel_get(void *data, int len, int *flags);      /* 1: there's something new */
int         duel_quiet(void);                       /* ms since the other side was last heard */
const char *duel_name(void);                        /* the other side */
void        duel_close(void);                       /* get up; the other side is told */
#endif
