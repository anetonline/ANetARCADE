/* A-Net Arcade -- cards, scores, settings.  See cards.h. */
#include "cards.h"
#include "files.h"
#include "term.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <process.h>
#define getpid _getpid
#define strcasecmp _stricmp
#else
#include <strings.h>
#include <unistd.h>
#endif
Config g_cfg = { "Your BBS", "Sysop", ".", 0, 100 };
Card g_card;
const char *const GAME_NAME[GAME_COUNT] = { "Hopper", "Star Swarm", "Paddle Battle", "Turtle Bridge", "Manhole", "Dot Muncher" };

static void trim(char *s)
{
    size_t n = strlen(s), k = 0;
    while (n && isspace((unsigned char)s[n - 1])) s[--n] = 0;
    while (isspace((unsigned char)s[k])) k++;
    memmove(s, s + k, n - k + 1);
}
static int yes(const char *s) { return !strcasecmp(s, "true") || !strcasecmp(s, "yes") || !strcmp(s, "1"); }
void cfg_load(void)
{
    FILE *f = fopen("anetarcade.cfg", "r");
    char line[700], *v;
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        if (!(v = strchr(line, '='))) continue;
        *v++ = 0; trim(line); trim(v);
        if (!strcmp(line, "BBS_NAME")) snprintf(g_cfg.bbs, sizeof g_cfg.bbs, "%s", v);
        else if (!strcmp(line, "SYSOP_NAME")) snprintf(g_cfg.sysop, sizeof g_cfg.sysop, "%s", v);
        else if (!strcmp(line, "EXPORT_HIGH_SCORES")) g_cfg.export_scores = yes(v);
        else if (!strcmp(line, "HIGH_SCORES_PATH")) snprintf(g_cfg.path, sizeof g_cfg.path, "%s", v);
        else if (!strcmp(line, "GAME_SPEED")) { int n = atoi(v); if (n >= 50 && n <= 200) g_cfg.speed = n; }
    }
    fclose(f);
}
static void ask(const char *what, char *out, size_t n)
{
    char b[600];
    printf("%s [%s]: ", what, out); fflush(stdout);
    if (!fgets(b, sizeof b, stdin)) return;
    trim(b);
    if (*b) snprintf(out, n, "%s", b);
}
int cfg_ask(void)
{
    char b[600];
    FILE *f;
    cfg_load();
    puts("\nA-NET ARCADE SETTINGS (Enter keeps what's in the brackets)\n");
    ask("BBS name", g_cfg.bbs, sizeof g_cfg.bbs);
    ask("Sysop name", g_cfg.sysop, sizeof g_cfg.sysop);
    strcpy(b, g_cfg.export_scores ? "yes" : "no"); ask("Write highscores.ans and highscores.asc? yes/no", b, sizeof b); g_cfg.export_scores = yes(b);
    if (g_cfg.export_scores) ask("Folder to write them in", g_cfg.path, sizeof g_cfg.path);
    snprintf(b, sizeof b, "%d", g_cfg.speed); ask("Game speed in percent, 50-200 (100 is normal, higher is faster)", b, sizeof b);
    if (atoi(b) >= 50 && atoi(b) <= 200) g_cfg.speed = atoi(b);
    f = fopen("anetarcade.cfg.tmp", "w");
    if (!f) { puts("Can't write anetarcade.cfg here."); return 1; }
    fprintf(f, "# A-Net Arcade configuration\nBBS_NAME=%s\nSYSOP_NAME=%s\nEXPORT_HIGH_SCORES=%s\nHIGH_SCORES_PATH=%s\nGAME_SPEED=%d\n", g_cfg.bbs, g_cfg.sysop, g_cfg.export_scores ? "true" : "false", g_cfg.path, g_cfg.speed);
    if (fclose(f) || !replace_file("anetarcade.cfg.tmp", "anetarcade.cfg")) { puts("Can't write anetarcade.cfg here."); return 1; }
    puts("Saved in anetarcade.cfg.");
    return 0;
}

/* ------------------------------------------------------------------ */
/*  Handles with |00-|15 colors                                        */
/* ------------------------------------------------------------------ */
static int pipe_at(const char *s) { return s[0] == '|' && isdigit((unsigned char)s[1]) && isdigit((unsigned char)s[2]) ? (s[1] - '0') * 10 + s[2] - '0' : -1; }
int pipe_len(const char *s) { int n = 0; while (*s) if (pipe_at(s) >= 0) s += 3; else { n++; s++; } return n; }
int pipe_put(int x, int y, const char *s, int bg)
{
    int c = WHITE, n = 0, k;
    while (*s) if ((k = pipe_at(s)) >= 0) { if (k < 16) c = k == bg ? DGRAY : k; s += 3; } else { scr_putc(x + n++, y, (unsigned char)*s++, ATTR(c, bg)); }
    return n;
}
void pipe_plain(char *out, unsigned n, const char *s)
{
    unsigned j = 0;
    while (*s && j + 1 < n) if (pipe_at(s) >= 0) s += 3; else { unsigned char c = (unsigned char)*s++; out[j++] = c >= 32 && c < 127 ? (char)c : '?'; }
    out[j] = 0;
}

/* ------------------------------------------------------------------ */
/*  Cards                                                              */
/* ------------------------------------------------------------------ */
static void card_path(char *out, size_t n)
{
    unsigned h = 2166136261u;
    const char *s;
    for (s = g_card.id; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
    snprintf(out, n, "data/player_%08x.dat", h);
}
void card_load(const char *id)
{
    char path[64], line[256], *v;
    FILE *f;
    int i;
    memset(&g_card, 0, sizeof g_card);
    snprintf(g_card.id, sizeof g_card.id, "%s", id && *id ? id : "unknown");
    card_path(path, sizeof path);
    if (!(f = fopen(path, "r"))) return;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!(v = strchr(line, '='))) continue;
        *v++ = 0;
        if (!strcmp(line, "handle")) snprintf(g_card.handle, sizeof g_card.handle, "%s", v);
        else if (!strcmp(line, "total")) g_card.total = strtoul(v, NULL, 10);
        else if (!strncmp(line, "best", 4) && (i = atoi(line + 4)) >= 0 && i < GAME_COUNT) g_card.best[i] = atol(v);
        else if (!strncmp(line, "plays", 5) && (i = atoi(line + 5)) >= 0 && i < GAME_COUNT) g_card.plays[i] = strtoul(v, NULL, 10);
    }
    fclose(f);
}
int card_save(void)
{
    char path[64], tmp[100];
    FILE *f;
    int i;
    card_path(path, sizeof path);
    snprintf(tmp, sizeof tmp, "%s.%d.tmp", path, (int)getpid());
    if (!(f = fopen(tmp, "w"))) return 0;
    fprintf(f, "handle=%s\ntotal=%lu\n", g_card.handle, g_card.total);
    for (i = 0; i < GAME_COUNT; i++) fprintf(f, "best%d=%ld\nplays%d=%lu\n", i, g_card.best[i], i, g_card.plays[i]);
    if (fclose(f)) { remove(tmp); return 0; }
    return replace_file(tmp, path);
}

/* ------------------------------------------------------------------ */
/*  The Hall of Fame: a line for every game played, time|game|score|handle.
 *  Today's challenge has its own file, with the day in front of that.   */
/* ------------------------------------------------------------------ */
long utc_today(void)
{
    time_t t = time(NULL);
    struct tm *tm = gmtime(&t);
    return tm ? (tm->tm_year + 1900) * 10000L + (tm->tm_mon + 1) * 100L + tm->tm_mday : 0;
}
int hall_load(int game, Hall *h, int max, long day)
{
    FILE *f = fopen(day ? "data/daily.dat" : "data/scores.dat", "r");
    char line[256], *p[4];
    int n = 0, i, k;
    if (!f) return 0;
    while (fgets(line, sizeof line, f)) {
        long s;
        line[strcspn(line, "\r\n")] = 0;
        p[0] = line;
        if (day && (atol(line) != day || !(p[0] = strchr(line, '|')))) continue;
        if (day) p[0]++;
        for (k = 1; k < 4 && (p[k] = strchr(p[k - 1], '|')); k++) *p[k]++ = 0;       /* the handle may hold more of them */
        if (k < 4 || atoi(p[1]) != game || (s = atol(p[2])) <= 0) continue;
        if (day) {                                          /* everybody's best try */
            for (i = 0; i < n && strcmp(h[i].handle, p[3]); i++) ;
            if (i < n) { if (h[i].score >= s) continue; memmove(h + i, h + i + 1, (size_t)(n - i - 1) * sizeof *h); n--; }
        }
        for (i = 0; i < n && h[i].score >= s; i++) ;
        if (i >= max) continue;
        memmove(h + i + 1, h + i, (size_t)((n < max ? n : max - 1) - i) * sizeof *h);
        h[i].score = s; h[i].when = atol(p[0]); snprintf(h[i].handle, sizeof h[i].handle, "%s", p[3]);
        if (n < max) n++;
    }
    fclose(f);
    return n;
}
static void export_scores(void)
{
    char path[400], tmp[440], bbs[80], who[80];
    int ansi, g, i, n;
    Hall h[5];
    size_t l = strlen(g_cfg.path);
    if (!g_cfg.export_scores) return;
    make_dir(g_cfg.path);
    pipe_plain(bbs, sizeof bbs, g_cfg.bbs);
    for (ansi = 0; ansi < 2; ansi++) {
        FILE *f;
        snprintf(path, sizeof path, "%s%shighscores.%s", g_cfg.path, l && strchr("/\\", g_cfg.path[l - 1]) ? "" : "/", ansi ? "ans" : "asc");
        snprintf(tmp, sizeof tmp, "%s.%d.tmp", path, (int)getpid());
        if (!(f = fopen(tmp, "wb"))) return;
        fprintf(f, "%s%*sA-NET ARCADE HIGH SCORES\r\n%s%*s%s\r\n", ansi ? "\x1b[0m\x1b[2J\x1b[H\x1b[1;35m" : "", 28, "", ansi ? "\x1b[1;36m" : "", 40 - (int)strlen(bbs) / 2, "", bbs);
        for (g = 0; g < GAME_COUNT; g++) {
            n = hall_load(g, h, 5, 0);
            fprintf(f, "\r\n%s  %s\r\n", ansi ? "\x1b[1;33m" : "", GAME_NAME[g]);
            for (i = 0; i < n; i++) { pipe_plain(who, sizeof who, h[i].handle); fprintf(f, "%s   %d. %s%9ld  %s%s\r\n", ansi ? "\x1b[0;36m" : "", i + 1, ansi ? "\x1b[1;32m" : "", h[i].score, ansi ? "\x1b[1;37m" : "", who); }
            if (!n) fprintf(f, "%s   No scores yet.\r\n", ansi ? "\x1b[0;37m" : "");
        }
        if (ansi) fprintf(f, "\x1b[0m");
        if (fclose(f)) remove(tmp); else replace_file(tmp, path);
    }
}
int card_record(int game, long score, long day)
{
    Hall h[HALL];
    void *lock;
    FILE *f;
    int n, i, place = 0;
    long now = (long)time(NULL);
    Card mine = g_card;
    lock = lock_file("data/scores.lock");
    card_load(mine.id);                                     /* another node may have played since */
    if (!g_card.total) g_card = mine;
    snprintf(g_card.handle, sizeof g_card.handle, "%s", mine.handle);
    g_card.plays[game]++; g_card.total++;
    if (!day && score > g_card.best[game]) g_card.best[game] = score;
    card_save();
    if (score <= 0) { if (lock) unlock_file(lock); return 0; }
    if (day) {                                              /* one day in the file: the first game of a new one clears it */
        long had = 0;
        char line[40];
        if ((f = fopen("data/daily.dat", "r"))) { if (fgets(line, sizeof line, f)) had = atol(line); fclose(f); }
        if ((f = fopen("data/daily.dat", had < day ? "w" : "a"))) { fprintf(f, "%ld|%ld|%d|%ld|%s\n", day, now, game, score, g_card.handle); fclose(f); }
    } else if ((f = fopen("data/scores.dat", "a"))) { fprintf(f, "%ld|%d|%ld|%s\n", now, game, score, g_card.handle); fclose(f); }
    n = hall_load(game, h, HALL, day);
    for (i = n - 1; i >= 0 && !place; i--) if (h[i].score == score && h[i].when == now && !strcmp(h[i].handle, g_card.handle)) place = i + 1;
    if (!day) export_scores();
    if (lock) unlock_file(lock);
    return place;
}
