/* A-Net Arcade -- games put aside.  See saves.h. */
#include "saves.h"
#include "cards.h"
#include "files.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#ifdef _WIN32
#include <process.h>
#define getpid _getpid
#else
#include <unistd.h>
#endif
typedef struct { char magic[8], id[80]; uint32_t version, size, game, diff, sum; int32_t score; } Head;

static uint32_t mix(uint32_t h, const void *p, size_t n) { const unsigned char *b = p; while (n--) h = (h ^ *b++) * 16777619u; return h; }
static uint32_t sum(Head h, const void *state) { h.sum = 0; return mix(mix(2166136261u, &h, sizeof h), state, h.size); }
static void path_as(int game, const char *ext, char *out, size_t n) { snprintf(out, n, "data/saves/%08x-%d.%s", (unsigned)mix(2166136261u, g_card.id, strlen(g_card.id)), game, ext); }
static void path_of(int game, char *out, size_t n) { path_as(game, "sav", out, n); }
void save_forget(int game) { char b[64]; path_as(game, "bak", b, sizeof b); remove(b); }
static void adopt(int game)
{
    char path[64], b[64];
    struct stat st;
    long age;
    path_of(game, path, sizeof path); path_as(game, "bak", b, sizeof b);
    if (stat(b, &st)) return;
    age = (long)(time(NULL) - st.st_mtime);
    if (age < 60 && age > -60) return;
    if (stat(path, &st)) rename(b, path); else remove(b);
}
static void *read_save(int game, Head *h)
{
    char path[64], *b = NULL;
    FILE *f;
    path_of(game, path, sizeof path);
    if (!(f = fopen(path, "rb"))) return NULL;
    if (fread(h, sizeof *h, 1, f) == 1 && !memcmp(h->magic, "AASAVE\r\n", 8) && !strncmp(h->id, g_card.id, sizeof h->id) && h->game == (uint32_t)game && h->size && h->size < 1u << 20 && h->diff < 3 && (b = malloc(h->size))
        && (fread(b, h->size, 1, f) != 1 || sum(*h, b) != h->sum)) { free(b); b = NULL; }
    fclose(f);
    return b;
}
int save_look(int game, unsigned size, long *score, int *diff)
{
    Head h;
    void *b;
    adopt(game);
    if (!(b = read_save(game, &h))) return SAVE_NONE;
    free(b);
    *score = h.score; *diff = (int)h.diff;
    return h.version == SAVE_VERSION && h.size == size ? SAVE_GOOD : SAVE_OLD;
}
/* A door stuck on a dead line stops writing its backup; after a minute the
 * player may have gone on with that one in another session.  Then this one has
 * nothing left to save or to score. */
static uint32_t s_sum;
static long s_when;
static uint32_t s_began;
void save_begin(void) { s_when = 0; s_began = (uint32_t)time(NULL); }
int save_mine(int game)
{
    char b[64];
    Head h;
    FILE *f;
    long quiet = (long)time(NULL) - s_when;
    int ok;
    if (!s_when || (quiet < 45 && quiet > -45)) return 1;
    path_as(game, "bak", b, sizeof b);
    if (!(f = fopen(b, "rb"))) return 0;
    ok = fread(&h, sizeof h, 1, f) == 1 && h.sum == s_sum;
    fclose(f);
    return ok;
}
int save_put(int game, int diff, long score, const void *state, unsigned size, int backup)
{
    char path[64], tmp[100];
    Head h;
    FILE *f;
    int ok;
    memset(&h, 0, sizeof h);
    memcpy(h.magic, "AASAVE\r\n", 8); snprintf(h.id, sizeof h.id, "%s", g_card.id);
    if (strlen(h.id) < 64) { uint32_t who[2]; who[0] = (uint32_t)getpid(); who[1] = s_began; memcpy(h.id + 72, who, sizeof who); }      /* behind the name: whose it is, so two alike aren't the same */
    h.version = SAVE_VERSION; h.size = size; h.game = (uint32_t)game; h.diff = (uint32_t)diff; h.score = (int32_t)score; h.sum = sum(h, state);
    make_dir("data"); make_dir("data/saves");
    path_as(game, backup ? "bak" : "sav", path, sizeof path); snprintf(tmp, sizeof tmp, "%s.%d.tmp", path, (int)getpid());
    if (!(f = fopen(tmp, "wb"))) return 0;
    ok = fwrite(&h, sizeof h, 1, f) == 1 && fwrite(state, size, 1, f) == 1;
    if (fclose(f) || !ok) { remove(tmp); return 0; }
    if (!replace_file(tmp, path)) return 0;
    if (backup) { s_sum = h.sum; s_when = (long)time(NULL); }
    return 1;
}
int save_drop(int game) { char path[64]; path_of(game, path, sizeof path); return remove(path) == 0; }
int save_take(int game, void *state, unsigned size)
{
    Head h;
    void *b = read_save(game, &h);
    int ok = b && h.version == SAVE_VERSION && h.size == size && save_drop(game);       /* two nodes: only one gets it */
    if (ok) memcpy(state, b, size);
    free(b);
    return ok;
}
