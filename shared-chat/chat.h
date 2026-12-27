#ifndef ANET_SHARED_CHAT_H
#define ANET_SHARED_CHAT_H
/* Only the main thread calls OpenDoors; network work is isolated. */
int anet_chat_config(const char *bbs,const char *game,int choice);
void anet_chat_start(const char *player,const char *caller,const char *game);
int anet_chat_enabled(void);
int anet_chat_counts(int *players,int *bbses,int *chatting); /* 0: hub not reached */
void anet_chat_status(int row,int col,int width);
void anet_chat_room(void);
void anet_chat_stop(void);
#endif
