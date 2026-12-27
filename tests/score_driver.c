/* Six boards against a stand-in hub (test_scores.py), with a score the hub
 * refuses waiting first in line. */
#include "../shared-chat/scores.c"
static int waiting(void) { char p[512]; int n = 0; while (queue_file(p, sizeof p, n)) n++; return n; }
int main(void)
{
    char path[512], replay[4096];
    int i, nth = 0, sent = 0;
    FILE *f;
    mkdir("data", 0755); mkdir("data/interbbs-queue", 0755);
    if (anet_scores_config("Test BBS")) return 1;
    if (!load_settings()) return 2;
    f = fopen("data/interbbs-queue/00000000000000000000000000000000.json", "wb");
    fprintf(f, "{\"game\":\"NOT A GAME!\",\"player\":\"x\",\"score\":5,\"event_id\":\"zz\"}"); fclose(f);
    for (i = 0; i < 6; i++) anet_scores_record(i, "|04Test`Player", 100 + i, 0);
    anet_scores_record(2, "TestPlayer", 77, today()); anet_scores_record(3, "TestPlayer", 78, 20200101);      /* a daily; one from long ago is dropped */
    if (waiting() != 9) return 5;
    for (i = 0; i < 20; i++) { int r = upload_one(nth); if (r == 0) nth++; else if (r < 0) nth = 0; else sent++; }     /* as worker() does */
    printf("sent %d, waiting %d\n", sent, waiting());
    if (sent != 8 || waiting() != 1) return 3;
    anet_scores_record(0, "TestPlayer", 100, 0); remove("data/interbbs-queue/00000000000000000000000000000000.json");
    if (!queue_file(path, sizeof path, 0) || !read_file(path, replay, sizeof replay) || upload_one(0) != 1) return 6;
    f = fopen(path, "wb"); fputs(replay, f); fclose(f);                  /* the same event again */
    if (upload_one(0) != 1 || waiting()) return 7;
    for (i = 0; i < 6; i++) { fetch_board(i); if (!connected[i] || !strstr(cache[i], "TestPlayer")) return 4; }
    for (i = 6; i < 12; i++) { AnetScore r[5]; int on, n; fetch_board(i); n = anet_scores_board(i - 6, 1, r, 5, &on); if (!connected[i] || !on || n != (i == 8) || (n && r[0].score != 77)) return 8; }
    puts("PASS: six boards, signed uploads, a refused score doesn't hold up the rest");
    return 0;
}
