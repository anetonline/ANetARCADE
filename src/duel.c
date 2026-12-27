/* A-Net Arcade -- two nodes, one game.  See duel.h.
 *
 * Clocks are never compared, only whether a file is still changing, so a
 * door that died leaves its table free by itself. */
#include "duel.h"
#include "files.h"
#include "term.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#define MAGIC 0x31445041u                           /* "APD1" */
typedef struct { uint32_t magic, sum, session, to, seq; int32_t flags, len; char name[68]; unsigned char data[DUEL_DATA]; } Record;

static struct { uint32_t session, seq; int alive; char name[68]; } s_look[DUEL_TABLES];
static uint64_t s_looked;
static FILE *s_mine, *s_theirs;
static int s_table, s_host;
static uint32_t s_session, s_to, s_seq, s_seen;
static uint64_t s_heard;
static char s_name[68], s_their_name[68];

static uint32_t sum(const Record *r)
{
    const unsigned char *b = (const unsigned char *)r;
    uint32_t h = 2166136261u;
    size_t i;
    for (i = 8; i < sizeof *r; i++) h = (h ^ b[i]) * 16777619u;
    return h;
}
static FILE *open_side(int table, int guest, int make)
{
    char path[40];
    FILE *f;
    snprintf(path, sizeof path, "data/duel%d%c.dat", table, guest ? 'b' : 'a');
    if (!(f = fopen(path, "r+b")) && make) f = fopen(path, "w+b");
    if (f) setvbuf(f, NULL, _IONBF, 0);
    return f;
}
static int get(FILE *f, Record *r)                  /* a record caught half written doesn't add up: next time */
{
    if (!f || fseek(f, 0, SEEK_SET) || fread(r, 1, sizeof *r, f) != sizeof *r) return 0;
    if (r->magic != MAGIC || r->sum != sum(r) || r->len < 0 || r->len > DUEL_DATA) return 0;
    r->name[sizeof r->name - 1] = 0;
    return 1;
}

void duel_look(void)
{
    int i;
    if (s_looked && term_now() - s_looked < 1000) return;      /* longer than a waiting host is ever quiet */
    s_looked = term_now();
    for (i = 0; i < DUEL_TABLES; i++) {
        Record r;
        FILE *f = open_side(i, 0, 0);
        if (get(f, &r)) {
            s_look[i].alive = r.session == s_look[i].session && r.seq != s_look[i].seq && !(r.flags & DUEL_LEFT) ? r.to ? 2 : 1 : 0;
            s_look[i].session = r.session; s_look[i].seq = r.seq; memcpy(s_look[i].name, r.name, sizeof r.name);
        } else memset(&s_look[i], 0, sizeof s_look[i]);
        if (f) fclose(f);
    }
}
const char *duel_waiting(int t) { return t >= 0 && t < DUEL_TABLES && s_look[t].alive == 1 ? s_look[t].name : NULL; }

static void sit(int table, int host, const char *name)
{
    static uint32_t n;
    s_table = table; s_host = host; s_seq = s_seen = 0; s_heard = term_now(); s_their_name[0] = 0;
    s_session = ((uint32_t)time(NULL) * 2654435761u ^ (uint32_t)term_now() * 40503u ^ (uint32_t)(uintptr_t)&host ^ ++n << 20) | 1;
    snprintf(s_name, sizeof s_name, "%s", name);
}
int duel_open(const char *name)
{
    void *lock;
    int i;
    duel_close();
    lock = lock_file("data/duel.lock");
    for (i = 0; i < DUEL_TABLES && !s_mine; i++) {
        Record r;
        FILE *f;
        if (s_look[i].alive) continue;
        f = open_side(i, 0, 1);
        if (!f) continue;
        if (get(f, &r) && !(r.flags & DUEL_LEFT) && (r.session != s_look[i].session || r.seq != s_look[i].seq)) { fclose(f); continue; }     /* somebody just sat down */
        sit(i, 1, name); s_mine = f; s_to = 0; duel_send(0, NULL, 0);
    }
    if (lock) unlock_file(lock);
    return s_mine != NULL;
}
int duel_join(int t, const char *name)
{
    void *lock;
    Record r, g;
    FILE *f, *m;
    int ok = 0;
    duel_close();
    lock = lock_file("data/duel.lock");
    f = open_side(t, 0, 0); m = open_side(t, 1, 1);
    if (m && get(f, &r) && r.session == s_look[t].session && !r.to && !(r.flags & DUEL_LEFT) && !(get(m, &g) && g.to == r.session && !(g.flags & DUEL_LEFT))) {
        sit(t, 0, name); s_mine = m; s_theirs = f; s_to = r.session; s_seen = r.seq;
        snprintf(s_their_name, sizeof s_their_name, "%s", r.name);
        duel_send(0, NULL, 0); ok = 1;
    } else { if (f) fclose(f); if (m) fclose(m); }
    if (lock) unlock_file(lock);
    return ok;
}
int duel_met(void)
{
    Record r;
    FILE *f;
    if (!s_mine || !s_host) return 0;
    if (s_to) return 1;
    f = open_side(s_table, 1, 0);
    if (get(f, &r) && r.to == s_session && !(r.flags & DUEL_LEFT)) {
        s_theirs = f; s_to = r.session; s_seen = 0; s_heard = term_now();
        snprintf(s_their_name, sizeof s_their_name, "%s", r.name);
        duel_send(0, NULL, 0);
        return 1;
    }
    if (f) fclose(f);
    return 0;
}
void duel_send(int flags, const void *data, int len)
{
    Record r;
    if (!s_mine || len < 0 || len > DUEL_DATA) return;
    memset(&r, 0, sizeof r);
    r.magic = MAGIC; r.session = s_session; r.to = s_to; r.seq = ++s_seq; r.flags = flags; r.len = len;
    memcpy(r.name, s_name, sizeof r.name);
    if (len) memcpy(r.data, data, (size_t)len);
    r.sum = sum(&r);
    if (!fseek(s_mine, 0, SEEK_SET)) { fwrite(&r, 1, sizeof r, s_mine); fflush(s_mine); }
}
int duel_get(void *data, int len, int *flags)
{
    Record r;
    if (!get(s_theirs, &r)) return 0;
    if (r.session != s_to) { *flags = DUEL_LEFT; return 0; }      /* the table has gone to others */
    if (r.seq == s_seen) return 0;
    s_seen = r.seq; s_heard = term_now(); *flags = r.flags;
    if (r.len != len) return 0;
    if (len) memcpy(data, r.data, (size_t)len);
    return 1;
}
int duel_quiet(void) { return (int)(term_now() - s_heard); }
const char *duel_name(void) { return s_their_name; }
void duel_close(void)
{
    if (s_mine) { duel_send(DUEL_LEFT, NULL, 0); fclose(s_mine); }
    if (s_theirs) fclose(s_theirs);
    s_mine = s_theirs = NULL; s_to = 0;
}
