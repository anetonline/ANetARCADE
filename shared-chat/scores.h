#ifndef ANET_SCORES_H
#define ANET_SCORES_H
int anet_scores_config(const char*);
int anet_scores_enabled(void);
void anet_scores_start(void);
void anet_scores_stop(void);
typedef struct {char player[80],bbs[80];long score;} AnetScore;
void anet_scores_record(int game,const char*handle,long score,long day); /* day 0: best ever; yyyymmdd: that day's challenge */
int anet_scores_board(int game,int daily,AnetScore*row,int max,int*online);
#endif
