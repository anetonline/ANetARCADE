/* A-Net Arcade -- a room full of arcade games, for BBSes.
 * by StingRay - A-Net Online BBS
 *
 * Entry point: OpenDoors set-up, the room, and the clock every game runs on. */
#include "OpenDoor.h"
#include "door.h"
#include "term.h"
#include "caps.h"
#include "stage.h"
#include "games.h"
#include "cards.h"
#include "saves.h"
#include "prefs.h"
#include "files.h"
#include "snd.h"
#include "hot.h"
#include "duel.h"
#include "paddle_view.h"
#include "version.h"
#include "chat.h"
#include "scores.h"
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define MENU_IDLE_MS (5 * 60 * 1000)
#define PLAY_IDLE_MS (5 * 60 * 1000)

static const Game *const GAMES[GAME_COUNT] = { &GAME_HOPPER, &GAME_SWARM, &GAME_PADDLE, &GAME_BRIDGE, &GAME_MANHOLE, &GAME_MUNCHER };     /* NULL: still being built */
static int s_level = MEDIUM, s_pick = 0;
static const char *const LEVEL[] = { "Easy", "Medium", "Hard" };

static void (*s_waiting)(void);                             /* a paused game that still has something to say */
static void backup(void);
static int relight(void);
static char s_foot[100];                                    /* the bottom line's text, while there is one */
static int s_hovers;                                        /* the arcade room wants to know where the mouse is */
static int wait_key(int ms)
{
    uint64_t end = term_now() + (uint64_t)ms;
    while (term_online() && term_now() < end) {
        int k;
        snd_poll(); snd_idle(); backup();
        if (s_waiting) s_waiting();
        if ((k = term_key(200)) == KEY_NONE) continue;
        if (k == KEY_HOVER && !s_hovers) { relight(); continue; }
        if (k == KEY_CLICK && !(k = hot_at(g_mouse_x, g_mouse_y))) continue;      /* nothing there */
        return k;
    }
    return KEY_NONE;
}
static void mouse(int mode) { term_mouse(g_prefs.mouse ? mode : MOUSE_OFF); }
static void page(const char *title)
{
    scr_clear(ATTR(GRAY, BLACK)); hot_clear(); s_foot[0] = 0; mouse(MOUSE_HOVER);
    scr_box(1, 1, 80, 23, ATTR(MAGENTA, BLACK), title);
}
/* a word on the lightbar: white on blue when it's lit, its key yellow */
static void lit_word(int x, int y, const char *t, int len, unsigned keys, int on)
{
    int i;
    for (i = 0; i < len; i++) {
        int key = i < 32 && keys >> i & 1;
        if (on && term_24bit()) scr_putc2(x + i, y, (unsigned char)t[i], key ? TC_RGB(255, 236, 120) : TC_RGB(255, 255, 255), TC_RGB(32, 48, 160));
        else scr_putc(x + i, y, (unsigned char)t[i], on ? ATTR(key ? YELLOW : WHITE, BLUE) : ATTR(key ? YELLOW : GRAY, BLACK));
    }
}
/* The bottom line: "~Left/~Right games   ~Q back".  What follows a ~ up to the
 * next space or / is a key; it and its words, up to three spaces, are one
 * thing to click, and light up under the mouse. */
static int s_foot_at;
static void footer(const char *text)
{
    static const struct { const char *name; int key; } K[] = { { "Left", KEY_LEFT }, { "Right", KEY_RIGHT }, { "Up", KEY_UP }, { "Down", KEY_DOWN }, { "Enter", KEY_ENTER }, { "Esc", KEY_ESC } };
    int n = 0, x;
    const char *p;
    if (text != s_foot) snprintf(s_foot, sizeof s_foot, "%s", text);
    for (p = s_foot; *p; p++) n += *p != '~';
    scr_fill(1, 24, 80, 1, ' ', ATTR(GRAY, BLACK));
    s_foot_at = 0;
    for (p = s_foot, x = 41 - n / 2; *p; ) {
        char w[80];
        int len = 0, key = 0, naming = 0;
        unsigned keys = 0, i;
        while (*p == ' ') { p++; x++; }
        if (!*p) break;
        while (*p && len < 78 && strncmp(p, "   ", 3) && !(len && *p == '~')) {
            if (*p == '~') { naming = 1; p++; for (i = 0; i < sizeof K / sizeof K[0]; i++) if (!strncmp(p, K[i].name, strlen(K[i].name))) key = K[i].key; if (!key) key = (unsigned char)*p; continue; }
            if (*p == ' ' || *p == '/') naming = 0;
            if (naming) keys |= 1u << len;
            w[len++] = *p++;
        }
        if (key) { int on = g_mouse_y == 24 && g_mouse_x >= x && g_mouse_x < x + len && g_prefs.mouse && term_mouse_ok(); if (on) s_foot_at = x; hot_area(x, 24, len, 1, key); lit_word(x, 24, w, len, keys, on); }
        else { w[len] = 0; scr_put(x, 24, w, ATTR(DGRAY, BLACK)); }
        x += len;
    }
}
static int relight(void)                                    /* the mouse moved: 1, that's all it did */
{
    int was = s_foot_at;
    if (!s_foot[0]) return 0;
    footer(s_foot);
    if (was != s_foot_at) scr_flush();
    return 1;
}

/* ------------------------------------------------------------------ */
/*  The player card                                                    */
/* ------------------------------------------------------------------ */
static int make_card(void)
{
    char b[HANDLE_MAX + 1];
    int n, k, i;
    snprintf(b, sizeof b, "%s", g_card.handle);
    n = (int)strlen(b);
    for (;;) {
        page(" YOUR PLAYER CARD ");
        scr_center(4, "What name goes on the high scores?", ATTR(WHITE, BLACK));
        scr_put(8, 7, "Name", ATTR(GRAY, BLACK)); scr_fill(14, 7, 60, 1, ' ', ATTR(WHITE, BLUE)); scr_printf(15, 7, ATTR(WHITE, BLUE), "%.56s_", b);
        scr_put(8, 9, "Shows as", ATTR(GRAY, BLACK)); pipe_put(18, 9, b, BLACK);
        scr_put(8, 12, "Add color with a code before any letter:", ATTR(GRAY, BLACK));
        for (i = 1; i < 16; i++) scr_printf(8 + (i - 1) % 8 * 8, 14 + (i - 1) / 8 * 2, ATTR(i, BLACK), "|%02d", i);
        scr_put(8, 19, "1 to 24 letters; the codes don't count.", ATTR(DGRAY, BLACK));
        footer(g_card.handle[0] ? "~Enter saves it   ~Esc leaves it as it was" : "~Enter saves it");
        scr_flush();
        k = term_key_typed(1000);
        if (k == KEY_HOVER) { relight(); continue; }
        if (k == KEY_CLICK) k = hot_at(g_mouse_x, g_mouse_y);
        snd_poll();
        if (!term_online()) return 0;
        if (k == KEY_NONE) continue;
        if (k == KEY_ESC && g_card.handle[0]) return 1;
        if (k == KEY_ENTER && pipe_len(b) >= 1 && pipe_len(b) <= 24) {
            char plain[80];
            pipe_plain(plain, sizeof plain, b);
            if (strspn(plain, " ") == strlen(plain)) continue;
            snprintf(g_card.handle, sizeof g_card.handle, "%s", b);
            card_save();
            return 1;
        }
        if (k == KEY_BKSP) { if (n) b[--n] = 0; }
        else if (k >= 32 && k < 127 && n < 56) { b[n++] = (char)k; b[n] = 0; if (pipe_len(b) > 24) b[--n] = 0; }
    }
}

/* ------------------------------------------------------------------ */
/*  Pages                                                              */
/* ------------------------------------------------------------------ */
/* a handle with its colors, cut to w */
static void put_name(int x, int y, const char *h, int w)
{
    char b[HANDLE_MAX + 1];
    snprintf(b, sizeof b, "%s", h);
    while (pipe_len(b) > w) b[strlen(b) - 1] = 0;
    pipe_put(x, y, b, BLACK);
}
/* The scores, this BBS beside all of them: best ever, or today's challenge.  1: Enter, on today's page.  The cabinet follows Left and Right. */
static int show_scores(int mark, int today)
{
    uint64_t idle = term_now();
    while (term_online() && term_now() - idle < MENU_IDLE_MS) {
        int game = s_pick, n, i, k, online = 0;
        Hall h[HALL];
        AnetScore a[12];
        page(today ? " TODAY'S CHALLENGE " : " HALL OF FAME ");
        scr_center(2, GAME_NAME[game], ATTR(YELLOW, BLACK));
        lit_word(29, 3, " Best ever ", 11, 0, !today); hot_area(29, 3, 11, 1, 'E'); lit_word(42, 3, " Today ", 7, 0, today); hot_area(42, 3, 7, 1, 'T');
        scr_put(3, 5, "THIS BBS", ATTR(LCYAN, BLACK)); scr_put(34, 5, "ALL BBSES", ATTR(LCYAN, BLACK));
        for (i = 0; i < 28; i++) scr_putc(3 + i, 6, 0xC4, ATTR(DGRAY, BLACK));
        for (i = 0; i < 45; i++) scr_putc(34 + i, 6, 0xC4, ATTR(DGRAY, BLACK));
        n = hall_load(game, h, HALL, today ? utc_today() : 0);
        for (i = 0; i < n; i++) {
            scr_printf(2, 7 + i, ATTR(mark == i + 1 ? YELLOW : DGRAY, BLACK), "%c%2d", mark == i + 1 ? 0xAF : ' ', i + 1);
            put_name(6, 7 + i, h[i].handle, 16); scr_printf(23, 7 + i, ATTR(LGREEN, BLACK), "%8ld", h[i].score);
        }
        if (!n) { scr_put(3, 8, "Nobody has played it yet.", ATTR(GRAY, BLACK)); scr_put(3, 9, "The top spot is free.", ATTR(GRAY, BLACK)); }
        n = anet_scores_board(game, today, a, 12, &online);
        for (i = 0; i < n; i++) {
            scr_printf(34, 7 + i, ATTR(DGRAY, BLACK), "%2d", i + 1); scr_printf(37, 7 + i, ATTR(WHITE, BLACK), "%.14s", a[i].player);
            scr_printf(52, 7 + i, ATTR(LGREEN, BLACK), "%8ld", a[i].score); scr_printf(62, 7 + i, ATTR(GRAY, BLACK), "%.17s", a[i].bbs);
        }
        if (!anet_scores_enabled()) { scr_put(34, 8, "Score sharing isn't set up on this BBS.", ATTR(GRAY, BLACK)); scr_put(34, 9, "The sysop can turn it on.", ATTR(DGRAY, BLACK)); }
        else if (!n) { scr_put(34, 8, online ? "Nobody has shared a score yet." : "Nothing from the hub yet.", ATTR(GRAY, BLACK)); }
        else if (!online) scr_put(45, 5, "(from last time)", ATTR(DGRAY, BLACK));
        if (today) {
            scr_center(20, "The same game for everybody on every BBS, on Medium, until midnight UTC.", ATTR(GRAY, BLACK));
            scr_center(21, "Play as often as you like: your best try counts.", ATTR(GRAY, BLACK));
        } else { char b[80]; snprintf(b, sizeof b, "Your best: %ld    Times played: %lu", g_card.best[game], g_card.plays[game]); scr_center(21, b, ATTR(GRAY, BLACK)); }
        footer(today ? "~Left game   ~Right game   ~T best ever   ~Enter play today's   ~Q back" : "~Left game   ~Right game   ~T today   ~Q back");
        scr_flush();
        k = wait_key(3000);
        if (k == KEY_NONE) continue;                        /* the hub may have answered */
        idle = term_now();
        if (k == KEY_LEFT || k == KEY_RIGHT) { s_pick = (s_pick + (k == KEY_LEFT ? GAME_COUNT - 1 : 1)) % GAME_COUNT; mark = 0; snd_sfx(SFX_SELECT); }
        else if (k == 'E' && !today) continue;
        else if (k == 'T' || k == 'E') { today = !today; mark = 0; snd_sfx(SFX_SELECT); }
        else return k == KEY_ENTER && today;
    }
    return 0;
}
static void show_help(int game)
{
    int i, k;
    page(" HOW TO PLAY ");
    scr_center(3, GAME_NAME[game], ATTR(YELLOW, BLACK));
    for (i = 0; GAMES[game] && GAMES[game]->help[i]; i++) scr_put(6, 6 + i, GAMES[game]->help[i], ATTR(GRAY, BLACK));
    footer("Any key or a click goes back"); hot_area(1, 1, 80, 24, KEY_ESC);
    scr_flush();
    k = wait_key(MENU_IDLE_MS); (void)k;
}
static void next_display(void)
{
    g_prefs.colors = caps_next_color(g_prefs.colors);
    caps_set_color(g_prefs.colors); scr_invalidate();
    prefs_save(g_card.id);
}
static void show_options(void)
{
    int sel = 0, k;
    for (;;) {
        static const char HOT[] = "DSMUN";
        const char *why = caps_hd_why_not();
        char t[5][70];
        int i, go = 0;
        snprintf(t[0], sizeof t[0], "Display    %s", caps_color_name(g_prefs.colors));
        snprintf(t[1], sizeof t[1], "Sound      %s", !snd_kind() ? "none on this terminal" : g_prefs.sound ? "on" : "off");
        snprintf(t[2], sizeof t[2], "Music      %s", !snd_music_ok() ? "none on this terminal" : g_prefs.music ? "on" : "off");
        snprintf(t[3], sizeof t[3], "Mouse      %s", !term_mouse_ok() ? "none on this terminal" : g_prefs.mouse ? "on" : "off");
        snprintf(t[4], sizeof t[4], "Name       ");
        page(" OPTIONS ");
        for (i = 0; i < 5; i++) {
            hot_area(8, 6 + i * 2, 64, 1, HOT[i]);
            scr_fill(8, 6 + i * 2, 64, 1, ' ', i == sel ? ATTR(WHITE, BLUE) : ATTR(GRAY, BLACK));
            scr_putc(9, 6 + i * 2, (unsigned char)HOT[i], i == sel ? ATTR(YELLOW, BLUE) : ATTR(YELLOW, BLACK));
            scr_put(12, 6 + i * 2, t[i], i == sel ? ATTR(WHITE, BLUE) : ATTR(GRAY, BLACK));
        }
        pipe_put(23, 14, g_card.handle, sel == 4 ? BLUE : BLACK);
        scr_printf(8, 17, ATTR(DGRAY, BLACK), "Your terminal: %.56s", caps_describe());
        if (why) scr_put(8, 18, why, ATTR(YELLOW, BLACK));
        footer("Up/Down and Enter, or the letter   ~Q back");
        scr_flush();
        k = wait_key(MENU_IDLE_MS);
        if (k == KEY_UP) sel = (sel + 4) % 5;
        else if (k == KEY_DOWN) sel = (sel + 1) % 5;
        else if (k == KEY_ENTER || k == ' ' || k == KEY_LEFT || k == KEY_RIGHT) go = 1;
        else { for (i = 0; i < 5; i++) if (k == HOT[i]) { sel = i; go = 1; } if (!go) return; }
        if (!go) continue;
        if (sel == 0) next_display();
        else if (sel == 1) { g_snd.sound = g_prefs.sound = !g_prefs.sound; prefs_save(g_card.id); snd_apply(); }
        else if (sel == 2) { g_snd.music = g_prefs.music = !g_prefs.music; prefs_save(g_card.id); snd_apply(); snd_music(MUS_LOBBY); }
        else if (sel == 3) { g_prefs.mouse = !g_prefs.mouse; prefs_save(g_card.id); }
        else if (!make_card()) return;
        snd_sfx(SFX_SELECT);
    }
}

/* ------------------------------------------------------------------ */
/*  Playing                                                            */
/* ------------------------------------------------------------------ */
static unsigned held_now(void)
{
    float s = term_stick();
    return (term_held(HOLD_UP) ? IN_UP : 0) | (term_held(HOLD_DOWN) ? IN_DOWN : 0) | (term_held(HOLD_LEFT) || s < -0.5f ? IN_LEFT : 0) | (term_held(HOLD_RIGHT) || s > 0.5f ? IN_RIGHT : 0) | (term_held(HOLD_FIRE) ? IN_FIRE : 0);
}
static unsigned key_dir(int k)
{
    switch (k) {
    case KEY_UP: case 'W': case '8': return IN_UP;
    case KEY_DOWN: case 'S': case 'X': case '2': return IN_DOWN;
    case KEY_LEFT: case 'A': case '4': return IN_LEFT;
    case KEY_RIGHT: case 'D': case '6': return IN_RIGHT;
    case ' ': case '5': case KEY_ENTER: return IN_FIRE;
    }
    return 0;
}
static void show(const Game *g, const char *pause)
{
    hot_clear();
    st_begin(); g->draw(); st_end();
    if (pause) { hot_clear(); st_banner(12, pause, ATTR(WHITE, BLUE)); } else g->over();
    scr_flush(); term_pace_sent();
}
/* The score goes on the card and to the hub, once.  From before_exit() too, when the caller hangs up in mid-game:
 * then, and after a long silence, the game is put aside (keep) if it's one that can be. */
enum { PLAY_NEW, PLAY_SAVED, PLAY_DAILY };
static int s_playing = -1, s_diff, s_can_save, s_duel, s_lost;      /* s_lost: the player has it in another session */
static long s_day;
static int record(int n, long score, long day)
{
    if (score > 0) anet_scores_record(n, g_card.handle, score, day);
    return card_record(n, score, day);
}
static void backup(void)
{
    static uint64_t last;
    if (s_playing < 0 || !s_can_save || term_now() - last < 10000 || GAMES[s_playing]->done()) return;
    last = term_now();
    if (s_lost || !save_mine(s_playing)) { s_lost = 1; return; }
    save_put(s_playing, s_diff, GAMES[s_playing]->score(), GAMES[s_playing]->state, GAMES[s_playing]->size, 1);
}
static int finish(int keep)
{
    int n = s_playing;
    const Game *g;
    if (n < 0) return 0;
    s_playing = -1; g = GAMES[n];
    if (s_can_save && (s_lost || !save_mine(n))) { s_lost = 1; return 0; }
    keep = keep && s_can_save && !g->done() && save_put(n, s_diff, g->score(), g->state, g->size, 0);
    if (s_can_save) save_forget(n);
    return keep ? 0 : record(n, g->score(), s_day);
}
static int play(int n, int how)                             /* its place on the board */
{
    const Game *g = GAMES[n];
    int step = 100000 / (TICKS * (how == PLAY_DAILY ? 100 : g_cfg.speed)), hold, since = 0, quit = 0, keep = 0, place, resumed = how == PLAY_SAVED;
    unsigned queued = 0, before = 0, seed = (unsigned)time(NULL) * 2654435761u ^ (unsigned)term_now();
    int click = 0, mx = 0, my = 0, point = 0, fire = 0;
    unsigned glide = 0;                                     /* the way it's going, on a terminal that only says "pressed" */
    uint64_t next, idle;
    snd_sfx(SFX_COIN);
    s_foot[0] = 0;
    s_day = 0; s_diff = s_level;
    if (how == PLAY_DAILY) { s_day = utc_today(); s_diff = MEDIUM; seed = ((unsigned)s_day * 8 + (unsigned)n) * 2654435761u; seed ^= seed >> 15; }
    if (how == PLAY_SAVED) { long was; save_look(n, g->size, &was, &s_diff); }
    g->start(s_diff, seed);
    if (how == PLAY_SAVED && !save_take(n, g->state, g->size)) return 0;
    s_can_save = how != PLAY_DAILY && !s_duel;
    s_playing = n; s_lost = 0; save_begin();
    st_open(g->picture); snd_music(g->music);
    mouse(g->mouse == 2 ? MOUSE_HOVER : MOUSE_CLICKS);
    hold = term_hold_start(); term_pace_reset();
    next = idle = term_now();
    while (!g->done() && !quit && !s_lost && term_online()) {
        uint64_t now = term_now();
        int k = term_key(next > now ? (int)(next - now) : 0), stopped = resumed;
        unsigned d;
        if (k == KEY_HOVER) { if (g_mouse_y > 1 && g_mouse_y < 24) { point = 1; idle = now; } k = KEY_NONE; }
        if (k == KEY_CLICK) {
            if ((k = hot_at(g_mouse_x, g_mouse_y)) == 0 && g_mouse_y > 1 && g_mouse_y < 24) { click = 1; point = g->mouse == 2; idle = term_now(); }
        }
        d = key_dir(k);
        if (k != KEY_NONE) idle = term_now();
        if (d & ~(unsigned)IN_FIRE) { point = 0; glide = d == glide || !(d & (unsigned)g->glide) ? 0 : d; }
        if (d == IN_FIRE && !hold) fire = TICKS / 3;            /* the key's own repeat keeps this going */
        if (d) queued = d;                                  /* the latest press counts, once */
        else if (k == 'M') { g_snd.sound = g_prefs.sound = !g_prefs.sound; prefs_save(g_card.id); snd_apply(); }
        else if (k == 'P' || k == 'Q' || k == KEY_ESC) stopped = 1;
        if (term_now() - idle > PLAY_IDLE_MS) stopped = 1;
        if (stopped) {
            static const char *const SAY[3] = { "PAUSED   Any key goes on   Q quits", "Leave the game?   Y yes, the score counts   N no", "Leave?   S save it for later   Y end it here   N play on" };
            int ask = !resumed && (k == 'Q' || k == KEY_ESC);
            term_hold_stop();
            for (;;) {
                const char *say = resumed ? "WELCOME BACK   Any key goes on   Q quits" : SAY[ask ? 1 + s_can_save : 0], *p;
                int x = 41 - (int)strlen(say) / 2;
                show(g, say);
                if (!ask) hot_area(1, 1, 80, 24, ' ');
                for (p = say; (p = strstr(p, "   ")); ) { p += 3; if (p[1] == ' ') hot_area(x + (int)(p - say) - 1, 12, (int)strcspn(p, " ") + 2 + (int)strcspn(p + 2, " ") + 1, 1, *p); }
                s_waiting = g->waiting;
                do { k = wait_key(PLAY_IDLE_MS); } while (ask && k != 'Y' && k != 'N' && k != KEY_ESC && k != KEY_NONE && k != KEY_ENTER && !(k == 'S' && s_can_save));
                if (ask || k != 'Q') break;
                ask = 1; resumed = 0;                       /* Q while it's paused: the same question */
            }
            resumed = 0;
            if (k == KEY_NONE || (ask && k == 'S')) quit = keep = 1;
            else if (ask && (k == 'Y' || (k == KEY_ENTER && !s_can_save))) quit = 1;
            else if (ask && k == KEY_ENTER) quit = keep = 1;                       /* Enter never throws a game away */
            s_waiting = NULL;
            hold = term_hold_start(); queued = before = glide = 0; click = fire = 0;
            next = idle = term_now();
            continue;
        }
        snd_poll(); backup();
        now = term_now();
        if (now < next) continue;
        if (now - next > 1000) next = now;                  /* the machine or the line stood still: don't race to catch up */
        while (next <= now && !g->done()) {
            Input in;
            in.held = hold ? held_now() : queued | (g->glide ? glide | (fire > 0 ? IN_FIRE : 0) : 0);
            if (fire > 0) fire--;
            if (g->mouse == 2 && g_mouse_down && point) in.held |= IN_FIRE;
            if (in.held & ~(unsigned)IN_FIRE && hold) point = 0;
            mx = g_mouse_x * 8 - 4; my = (g_mouse_y - 2) * 16 + 8;
            if (in.held) idle = now;
            in.go = queued | (in.held & ~before);
            if (hold && g->repeat && in.held == before && in.held) { if (++since >= g->repeat + 3) { in.go |= in.held; since = 3; } } else since = 0;
            before = in.held; queued = 0;
            in.click = click; in.mx = mx; in.my = my; in.point = point; click = 0;
            if (in.click && !in.go && g->click) g->click(&in);
            g->tick(&in);
            next += (uint64_t)step;
        }
        if (term_pace_ready(step)) show(g, NULL);
    }
    term_hold_stop();
    if (!term_online()) keep = 1;
    place = finish(keep);
    if (!term_online()) return 0;
    if (s_lost) { show(g, "You went on with this game in another call"); wait_key(6000); }
    else if (!quit) {
        uint64_t end = term_now() + 3500;
        show(g, NULL);
        while (term_now() < end && term_online()) { snd_poll(); if (term_key(100) != KEY_NONE && end - term_now() < 2300) break; }
    }
    snd_music(MUS_LOBBY);
    return place;
}
/* the scores, and from there today's challenge, over and over if they like */
static void scores(int place, int today)
{
    for (; show_scores(place, today) && term_online(); today = 1) {
        if (s_pick == G_PADDLE) { s_duel = 0; paddle_mode(PV_COMPUTER); }
        place = play(s_pick, PLAY_DAILY);
    }
}
/* a game against the machine: the one put aside, or a new one */
static void sit_down(int n)
{
    long score = 0;
    int diff = 0, how = PLAY_NEW, sel = 0, k, place, got = save_look(n, GAMES[n]->size, &score, &diff);
    s_duel = 0;
    while (got == SAVE_GOOD) {
        static const char *const WHAT[2] = { "Go on where you left it", "Start a new game" };
        int i;
        page(" SAVED GAME ");
        scr_center(5, GAME_NAME[n], ATTR(YELLOW, BLACK));
        scr_center(7, "You have a game waiting here.", ATTR(WHITE, BLACK));
        { char b[60]; snprintf(b, sizeof b, "%ld points, on %s", score, LEVEL[diff]); scr_center(9, b, ATTR(LGREEN, BLACK)); }
        for (i = 0; i < 2; i++) {
            uint8_t a = i == sel ? ATTR(WHITE, BLUE) : ATTR(GRAY, BLACK);
            hot_area(24, 12 + i * 2, 34, 1, '1' + i); scr_fill(24, 12 + i * 2, 34, 1, ' ', a); scr_printf(26, 12 + i * 2, a, "%c  %s", '1' + i, WHAT[i]);
        }
        scr_center(18, "A new game ends the saved one: its score goes on the board.", ATTR(DGRAY, BLACK));
        footer("Up/Down and Enter, or the number   ~Q back");
        scr_flush();
        k = wait_key(MENU_IDLE_MS);
        if (k == KEY_NONE || k == 'Q' || k == KEY_ESC) return;
        if (k == KEY_UP || k == KEY_DOWN) { sel = !sel; continue; }
        if (k == '1' || k == '2') sel = k - '1'; else if (k != KEY_ENTER && k != ' ') continue;
        how = sel ? PLAY_NEW : PLAY_SAVED;
        break;
    }
    if (got != SAVE_NONE && how == PLAY_NEW && save_drop(n)) record(n, score, 0);       /* the one from before an update too */
    if ((place = play(n, how))) scores(place, 0);
}

/* ------------------------------------------------------------------ */
/*  Paddle Battle: against whom?                                       */
/* ------------------------------------------------------------------ */
static void paddle_menu(void)
{
    int sel = 0;
    uint64_t idle = term_now();
    while (term_online() && term_now() - idle < MENU_IDLE_MS) {
        int at[DUEL_TABLES], n = 0, i, k;
        duel_look();
        for (i = 0; i < DUEL_TABLES; i++) if (duel_waiting(i)) at[n++] = i;
        if (sel > n + 1) sel = n + 1;
        page(" PADDLE BATTLE ");
        scr_center(4, "First to 7. Who do you want to play?", ATTR(WHITE, BLACK));
        for (i = 0; i < n + 2; i++) {
            int y = 7 + i * (n > 5 ? 1 : 2);
            uint8_t a = i == sel ? ATTR(WHITE, BLUE) : ATTR(GRAY, BLACK);
            hot_area(12, y, 56, 1, '1' + i); scr_fill(12, y, 56, 1, ' ', a);
            scr_printf(14, y, a, "%c", '1' + i);
            if (i == 0) scr_put(17, y, "The computer: eight players, each better than the last", a);
            else if (i == n + 1) scr_put(17, y, "A friend on another node: wait for one here", a);
            else { int w; scr_put(17, y, "Join", a); w = pipe_put(22, y, duel_waiting(at[i - 1]), i == sel ? BLUE : BLACK); scr_put(23 + w, y, "who is waiting!", a); }
        }
        footer("Up/Down and Enter, or the number   ~Q back");
        scr_flush();
        if ((k = wait_key(1100)) == KEY_NONE) continue;
        idle = term_now();
        if (k == 'Q' || k == KEY_ESC) return;
        if (k == KEY_UP) sel = (sel + n + 1) % (n + 2);
        else if (k == KEY_DOWN) sel = (sel + 1) % (n + 2);
        else if (k >= '1' && k < '1' + n + 2) { sel = k - '1'; k = KEY_ENTER; }
        if (k != KEY_ENTER && k != ' ') continue;
        if (sel == 0) { paddle_mode(PV_COMPUTER); sit_down(G_PADDLE); return; }
        if (sel <= n) {
            if (duel_join(at[sel - 1], g_card.handle)) { paddle_mode(PV_GUEST); s_duel = 1; k = play(G_PADDLE, PLAY_NEW); duel_close(); if (k) scores(k, 0); }
            else { scr_center(21, "Too late, somebody else took that seat.", ATTR(LRED, BLACK)); scr_flush(); wait_key(2000); }
        } else if (duel_open(g_card.handle)) {
            uint64_t t0 = term_now();
            page(" PADDLE BATTLE ");
            scr_center(9, "Waiting for a friend to sit down across from you.", ATTR(WHITE, BLACK));
            scr_center(11, "Callers on other nodes see your name in the arcade room.", ATTR(GRAY, BLACK));
            footer("~Q stop waiting");
            for (k = KEY_NONE; term_online() && !duel_met() && k != 'Q' && k != KEY_ESC && term_now() - t0 < 15 * 60 * 1000; ) {
                int s = (int)((term_now() - t0) / 1000);
                char b[20];
                duel_send(0, NULL, 0);
                snprintf(b, sizeof b, " %d:%02d ", s / 60, s % 60); scr_center(14, b, ATTR(LCYAN, BLACK)); scr_flush();
                k = wait_key(200);
            }
            if (term_online() && duel_met()) { snd_sfx(SFX_FRIEND); paddle_mode(PV_HOST); s_duel = 1; k = play(G_PADDLE, PLAY_NEW); } else k = 0;
            duel_close();
            if (k) scores(k, 0);
        } else { scr_center(21, "Every table is taken.", ATTR(LRED, BLACK)); scr_flush(); wait_key(2000); }
        idle = term_now();
    }
}

/* ------------------------------------------------------------------ */
/*  The room                                                           */
/* ------------------------------------------------------------------ */
typedef struct { const char *word; int at, key; const char *hint; } BarItem;    /* at: which letter is the key */
static const BarItem BAR[] = {
    { "Play", 0, 'P', "Sit down at this cabinet" },
    { "Today", 0, 'T', "Today's challenge: the same game for everybody, on every BBS" },
    { "Scores", 0, 'S', "The best on this BBS, and on all of them" },
    { "Difficulty", 0, 'D', "Easy, Medium or Hard" },
    { "How to play", 0, 'H', "The rules, the keys and a few hints" },
    { "Options", 0, 'O', "Display, sound, music and mouse" },
    { "Name", 0, 'N', "The name on your player card" },
    { "Chat", 0, 'C', "Talk with callers on other BBSes" },
    { "Quit", 0, 'Q', "Back to the BBS" },
};
static int s_bar, s_in_bar;                                 /* what's lit, and whether the arrows move that or the cabinets */
static int bar_count(void) { return (int)(sizeof BAR / sizeof BAR[0]) - !anet_chat_enabled(); }
static const BarItem *bar_item(int i) { return &BAR[i >= 7 && !anet_chat_enabled() ? i + 1 : i]; }
static void room(int fresh)
{
    static const char *const ABOUT[GAME_COUNT] = { "Road, river, home. Five frogs are counting on you.", "Alien squadrons that dive. Shoot first.", "First to 7. Bring a friend on another node.",
                                                   "Carry the parcels over the backs of diving turtles.", "Four holes, one cover, a lot of people looking up.", "Eat every dot. Mind who's behind you." };
    static int was = -1;
    int i, p, b, c;
    if (fresh) was = -1;
    if (caps_hd_on()) {
        if (was != s_pick) {                                /* the picture again, with the light on another cabinet */
            char m[200];
            const HdRect *r = &g_hds->rect[HD_PICK];
            if (was < 0) st_still(PIC_ROOM, 19); else st_again();
            if (caps_hd_on()) {
                snprintf(m, sizeof m, "\x1b_SyncTERM:P;Paste;B=1;MBUF;SX=%d;SY=%d;SW=%d;SH=%d;MX=%d;MY=%d;DX=%d;DY=%d\x1b\\", r->x, r->y, r->w, r->h, r->x, r->y, (8 + s_pick * 104) * g_hds->cw / 8, 74 * g_hds->ch / 16);
                scr_pre(m);
            }
        }
    }
    if (!caps_hd_on()) {
        st_still(PIC_ROOM, 19);
        for (i = 0; i < GAME_COUNT; i++) {
            char name[20], *sp;
            int x = 2 + i * 13, on = i == s_pick;
            snprintf(name, sizeof name, "%s", GAME_NAME[i]);
            sp = strchr(name, ' ');
            if (sp) *sp++ = 0;
            scr_fill(x + 1, 5, 11, 2, ' ', on ? ATTR(WHITE, RED) : ATTR(GRAY, BLACK));
            scr_printf(x + 1 + (11 - (int)strlen(name)) / 2, 5, on ? ATTR(YELLOW, RED) : ATTR(GRAY, BLACK), "%s", name);
            if (sp) scr_printf(x + 1 + (11 - (int)strlen(sp)) / 2, 6, on ? ATTR(YELLOW, RED) : ATTR(GRAY, BLACK), "%s", sp);
            if (on) scr_put(x + 1, 19, "\xdf\xdf\xdf\xdf\xdf\xdf\xdf\xdf\xdf\xdf\xdf", ATTR(YELLOW, BLACK));
        }
    }
    was = s_pick;
    hot_clear(); s_foot[0] = 0;
    for (i = 0; i < GAME_COUNT; i++) hot_area(2 + i * 13, 5, 13, 15, '1' + i);
    scr_fill(1, 20, 80, 5, ' ', ATTR(GRAY, BLACK));
    scr_printf(3, 20, ATTR(YELLOW, BLACK), "%s", GAME_NAME[s_pick]);
    scr_put(3 + (int)strlen(GAME_NAME[s_pick]) + 2, 20, GAMES[s_pick] ? ABOUT[s_pick] : "Still being built. Come back soon.", ATTR(WHITE, BLACK));
    scr_put(3, 21, "Player", ATTR(DGRAY, BLACK)); i = pipe_put(10, 21, g_card.handle, BLACK);
    scr_printf(12 + i, 21, ATTR(GRAY, BLACK), "Your best %ld", g_card.best[s_pick]);
    { long sc; int df; char b[30]; if (save_look(s_pick, GAMES[s_pick]->size, &sc, &df) == SAVE_GOOD) { snprintf(b, sizeof b, "%ld", g_card.best[s_pick]); scr_put(12 + i + 13 + (int)strlen(b), 21, "Saved game", ATTR(LGREEN, BLACK)); } }
    scr_printf(80 - 2 - (int)strlen(LEVEL[s_level]) - 12, 21, ATTR(GRAY, BLACK), "Difficulty: "); scr_put(80 - 2 - (int)strlen(LEVEL[s_level]), 21, LEVEL[s_level], ATTR(LGREEN, BLACK));
    hot_area(80 - 14 - (int)strlen(LEVEL[s_level]), 21, 14 + (int)strlen(LEVEL[s_level]), 1, 'D');
    {
        int n = bar_count(), x = 2;
        for (i = p = 0; i < n; i++) p += (int)strlen(bar_item(i)->word) + 2;
        for (i = 0, x = 41 - p / 2; i < n; i++) {
            const BarItem *it = bar_item(i);
            char w[24];
            int len = snprintf(w, sizeof w, " %s ", it->word);
            lit_word(x, 22, w, len, 1u << (1 + it->at), i == s_bar); hot_area(x, 22, len, 1, it->key);
            x += len;
        }
        scr_center(23, s_in_bar || s_bar ? bar_item(s_bar)->hint : "Left/Right pick a game, Enter plays it, Down goes to the menu", ATTR(LCYAN, BLACK));
    }
    duel_look();
    for (i = 0; i < DUEL_TABLES && !duel_waiting(i); i++) { }
    if (i < DUEL_TABLES) { i = pipe_put(3, 24, duel_waiting(i), BLACK); scr_put(4 + i, 24, "wants a game of Paddle Battle!", ATTR(LGREEN, BLACK)); }
    else if (anet_chat_enabled()) {
        if (anet_chat_counts(&p, &b, &c)) scr_printf(3, 24, ATTR(LCYAN, BLACK), "Shared chat: %d playing on %d BBSes, %d in chat", p, b, c);
        else scr_put(3, 24, "Shared chat: looking for the hub...", ATTR(DGRAY, BLACK));
    } else scr_printf(3, 24, ATTR(DGRAY, BLACK), "%.50s", g_cfg.bbs);
    scr_printf(61, 24, ATTR(DGRAY, BLACK), "A-Net Arcade %s", ARCADE_VERSION);
    scr_flush();
}
/* before anything that reads the keys without term_key(): no more reports, and none on their way */
static void no_mouse(void) { if (g_prefs.mouse && term_mouse_ok()) { term_mouse(MOUSE_OFF); term_drain(1000, 0); } }
static void lobby(void)
{
    uint64_t idle = term_now();
    int fresh = 1;
    snd_music(MUS_LOBBY);
    while (term_online() && term_now() - idle < MENU_IDLE_MS) {
        int k, go = 0;
        room(fresh); fresh = 0; mouse(MOUSE_HOVER);
        s_hovers = 1; k = wait_key(3000); s_hovers = 0;
        if (k == KEY_NONE) continue;                        /* the chat line may have changed */
        idle = term_now();
        if (k == KEY_HOVER) {                               /* the cabinet under the mouse lights up */
            int at = hot_at(g_mouse_x, g_mouse_y), i;
            if (at >= '1' && at < '1' + GAME_COUNT) { s_pick = at - '1'; s_bar = s_in_bar = 0; }
            else if (g_mouse_y == 22) for (i = 0; i < bar_count(); i++) if (bar_item(i)->key == at) { s_bar = i; s_in_bar = 1; }
            continue;
        }
        if (k == KEY_DOWN) { if (!s_in_bar) { s_in_bar = 1; snd_sfx(SFX_SELECT); } continue; }
        if (k == KEY_UP) { s_in_bar = s_bar = 0; continue; }
        if (s_in_bar && (k == KEY_LEFT || k == KEY_RIGHT)) { s_bar = (s_bar + (k == KEY_LEFT ? bar_count() - 1 : 1)) % bar_count(); snd_sfx(SFX_SELECT); continue; }
        if (k == KEY_ENTER || k == ' ') k = bar_item(s_bar)->key;
        if (k == KEY_LEFT) { s_pick = (s_pick + GAME_COUNT - 1) % GAME_COUNT; snd_sfx(SFX_SELECT); }
        else if (k == KEY_RIGHT) { s_pick = (s_pick + 1) % GAME_COUNT; snd_sfx(SFX_SELECT); }
        else if (k >= '1' && k < '1' + GAME_COUNT) { s_pick = k - '1'; go = 1; }
        else if (k == 'P') go = 1;
        else if (k == 'D') { s_level = (s_level + 1) % 3; snd_sfx(SFX_SELECT); }
        else if (k == 'H' || k == '?') { show_help(s_pick); fresh = 1; }
        else if (k == 'S' || k == 'I') { scores(0, 0); fresh = 1; }
        else if (k == 'T') { scores(0, 1); fresh = 1; }
        else if (k == 'O') { show_options(); fresh = 1; }
        else if (k == 'N') { make_card(); fresh = 1; }
        else if (k == 'C' && anet_chat_enabled()) { scr_clear(ATTR(GRAY, BLACK)); scr_flush(); no_mouse(); anet_chat_room(); scr_invalidate(); fresh = 1; }
        else if (k == 'Q' || k == KEY_ESC) return;
        if (go && GAMES[s_pick]) { if (s_pick == G_PADDLE) paddle_menu(); else sit_down(s_pick); fresh = 1; }
        idle = term_now();
    }
}
static void goodbye(void)
{
    page(" SEE YOU NEXT TIME ");
    scr_center(8, "Thanks for playing!", ATTR(YELLOW, BLACK));
    scr_center(11, "Back to", ATTR(GRAY, BLACK)); scr_center(12, g_cfg.bbs, ATTR(LCYAN, BLACK));
    scr_flush(); snd_music(MUS_NONE); no_mouse(); term_sleep(900);
    scr_clear(ATTR(GRAY, BLACK)); scr_flush();
}

static void before_exit(void)                               /* a dropped line and an expired time limit come here too */
{
    finish(1);
    duel_close();
    anet_scores_stop();
    anet_chat_stop();
    term_pads_stop();
    snd_stop();
    term_hold_stop();
    caps_stop();
    term_shutdown();
}
int main(int argc, char *argv[])
{
    if (argc == 2 && (!strcmp(argv[1], "--version") || !strcmp(argv[1], "--arcade-version"))) { printf("ANetARCADE %s\nBuild marker: ANETARCADE-%s\n", ARCADE_VERSION, ARCADE_VERSION); return 0; }
    go_home(argc, argv);
#ifndef _WIN32
    signal(SIGPIPE, SIG_IGN);                               /* a hang-up reads as lost carrier, it doesn't kill the door */
#endif
    make_dir("data");
    cfg_load();
    if (argc == 2 && !strcmp(argv[1], "--arcade-config")) return cfg_ask() || anet_scores_config(g_cfg.bbs) || anet_chat_config(g_cfg.bbs, "anetarcade", -1);      /* setup, all of it */
    if (argc == 2 && !strcmp(argv[1], "--scores-config")) return anet_scores_config(g_cfg.bbs);
    if (argc == 2 && !strcmp(argv[1], "--chat-config")) return anet_chat_config(g_cfg.bbs, "anetarcade", -1);
    fix_drop_file(argc, argv);
    od_parse_cmd_line(argc, argv);
    od_control.od_disable |= DIS_NAME_PROMPT | DIS_BPS_SETTING;
    snprintf(od_control.od_prog_name, sizeof od_control.od_prog_name, "A-Net Arcade");
    snprintf(od_control.od_prog_version, sizeof od_control.od_prog_version, "%s", ARCADE_VERSION);
    od_init();
    drop_cleanup();
    { FILE *f = fopen(".anetarcade-maintenance", "r"); if (f) { fclose(f); od_printf("A-Net Arcade is being updated. Please try again shortly.\n\r"); od_exit(0, FALSE); return 0; } }
    od_control.od_page_pausing = FALSE;
    od_control.od_inactivity = 0;                           /* our own idle timers */
    od_set_statusline(STATUS_NONE);
    { const char *id = od_get_user_id(); card_load(id && *id ? id : od_control.user_name); }
    od_control.od_before_exit = before_exit;
    prefs_load(g_card.id);
    term_init();
    caps_detect();
    caps_start(); term_pads_start();
    caps_set_color(g_prefs.colors);
    g_snd.sound = g_prefs.sound; g_snd.music = g_prefs.music;
    snd_start();
    if (g_card.handle[0] || make_card()) {
        anet_scores_start();
        anet_chat_start(g_card.handle, g_card.id, "anetarcade");
        lobby();
        if (term_online()) goodbye();
    }
    od_exit(0, FALSE);
    return 0;
}
