/* A-Net Arcade -- what a game is drawn on: a still picture under the text row
 * at the top, and sprites that move over it, in the same units (640 x 352) as
 * HD pictures or as half blocks. */
#ifndef AA_STAGE_H
#define AA_STAGE_H
#include "term.h"
#include "hd.h"
void st_open(int picture);                   /* PIC_*; again after anything else was on the screen */
void st_begin(void);
void st_sprite(int id, int x, int y);        /* HD_*; cut off at the edges */
void st_banner(int row, const char *text, uint8_t attr);     /* a line in the middle, over it all */
void st_picture(int picture);                /* another one from here on, between frames or first thing after st_begin() */
void st_stamp(int id, int x, int y);         /* before any sprite: becomes part of the picture... */
void st_stamped(void);                       /* ...after this */
void st_end(void);                           /* the caller then does scr_flush() */
void st_still(int picture, int rows);        /* a whole picture and nothing moving: menus */
void st_again(void);                         /* the st_still() picture back, without sending it (HD) */
#endif
