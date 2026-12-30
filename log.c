/* The plays: `.scrobbler.log` (AUDIOSCROBBLER/1.1) and the app's own copy of what it has seen, so that the
 * history stays when the log is uploaded and deleted. SPDX-License-Identifier: MIT */
#include "app.h"

/* ---- Ids: a table from a text to a number ---- */
typedef struct { char **keys; int *ids; int room, count; } ids;
static int id_of(ids *t, const char *key) {
    if (t->count * 2 >= t->room) {
        ids n = {.room = t->room ? t->room * 2 : 1024, .count = t->count};
        n.keys = xalloc(NULL, (size_t)n.room * sizeof(char *));
        n.ids = xalloc(NULL, (size_t)n.room * sizeof(int));
        memset(n.keys, 0, (size_t)n.room * sizeof(char *));
        for (int i = 0; i < t->room; i++) {
            if (!t->keys[i]) continue;
            int at = (int)(hash_str(t->keys[i]) % (unsigned)n.room);
            while (n.keys[at]) at = (at + 1) % n.room;
            n.keys[at] = t->keys[i];
            n.ids[at] = t->ids[i];
        }
        free(t->keys); free(t->ids);
        *t = n;
    }
    int at = (int)(hash_str(key) % (unsigned)t->room);
    while (t->keys[at]) {
        if (!strcmp(t->keys[at], key)) return t->ids[at];
        at = (at + 1) % t->room;
    }
    t->keys[at] = xstrdup(key);
    t->ids[at] = t->count;
    return t->count++;
}
static void ids_free(ids *t) {
    for (int i = 0; i < t->room; i++) free(t->keys[i]);
    free(t->keys); free(t->ids);
}

static void add(history *h, int64_t ts, const char *artist, const char *album, const char *title, int duration) {
    if (h->count == h->room) h->plays = xalloc(h->plays, (size_t)(h->room = h->room ? h->room * 2 : 256) * sizeof(play));
    h->plays[h->count++] = (play){.ts = ts, .artist = xstrdup(artist), .album = xstrdup(album),
                                  .title = xstrdup(title), .duration = duration};
}

/* Lines: artist, album, title, track, length, rating, time, id - separated by tabs. Skipped plays ("S") and
 * damaged lines are left out. `text` is changed. */
static void parse(history *h, char *text, int offset_minutes) {
    bool local = false;
    if (!strncmp(text, "\xEF\xBB\xBF", 3)) text += 3;
    for (char *line = text, *next; line && *line; line = next) {
        next = strchr(line, '\n');
        if (next) *next++ = 0;
        line[strcspn(line, "\r")] = 0;
        if (*line == '#') {
            if (!strncmp(line, "#TZ/", 4)) local = strcmp(line + 4, "UTC") != 0;
            continue;
        }
        char *f[8] = {0};
        int n = 0;
        for (char *at = line; at && n < 8; n++) {
            f[n] = at;
            at = strchr(at, '\t');
            if (at) *at++ = 0;
        }
        if (n < 7 || !*f[0] || !*f[2] || strcmp(f[5], "L")) continue;
        char *end;
        long long ts = strtoll(f[6], &end, 10);
        long length = strtol(f[4], NULL, 10);
        if (end == f[6] || ts <= 0 || ts > 4102444800LL) continue;
        if (local) ts -= (long long)offset_minutes * 60;
        if (length < 0 || length > 86400) length = 0;
        add(h, ts, f[0], f[1], f[2], (int)length);
    }
}

static int newest(const void *a, const void *b) {
    const play *x = a, *y = b;
    if (x->ts != y->ts) return x->ts < y->ts ? 1 : -1;
    int c = strcmp(x->title, y->title);
    return c ? c : strcmp(x->artist, y->artist);
}

static void free_play(play *p) { free((char *)p->artist); free((char *)p->album); free((char *)p->title); }

static void save(y2_program *p, const history *h) {
    char *out = NULL;
    size_t size = 0;
    FILE *f = open_memstream(&out, &size);
    if (!f) return;
    fprintf(f, "#AUDIOSCROBBLER/1.1\n#TZ/UTC\n");
    /* At most the newest 100,000 plays: some 10 MB, well under what y2_read takes. */
    for (int i = 0; i < h->count && i < 100000; i++) {
        const play *s = &h->plays[i];
        fprintf(f, "%s\t%s\t%s\t\t%d\tL\t%lld\t\n", s->artist, s->album, s->title, s->duration, (long long)s->ts);
    }
    if (!fclose(f) && y2_save(p, "history.log", out, size)) perror("history.log");
    free(out);
}

static void unload(history *h) {
    for (int i = 0; i < h->count; i++) free_play(&h->plays[i]);
    for (int i = 0; i < h->group_count; i++) {
        free((char *)h->groups[i].artist); free((char *)h->groups[i].album); free((char *)h->groups[i].title);
    }
    free(h->plays); free(h->groups);
    memset(h, 0, sizeof(*h));
}

void history_load(y2_program *p, history *h, int offset_minutes) {
    unload(h);
    char *hidden = y2_load(p, "hidden", NULL);
    if (hidden) h->hidden_before = strtoll(hidden, NULL, 10);
    free(hidden);

    char *kept = y2_load(p, "history.log", NULL);
    if (kept) parse(h, kept, offset_minutes);
    free(kept);
    int before = h->count;

    int fd = y2_open_file(p, "internal/.scrobbler.log");
    h->log_found = fd >= 0;
    char *log = fd >= 0 ? y2_read(fd, NULL) : NULL;
    if (log) parse(h, log, offset_minutes);
    free(log);

    if (h->count) qsort(h->plays, (size_t)h->count, sizeof(play), newest);
    /* One play is one start time of one song: the log and the copy say many twice. */
    int n = 0;
    for (int i = 0; i < h->count; i++) {
        play *s = &h->plays[i];
        play *last = n ? &h->plays[n - 1] : NULL;
        if (s->ts <= h->hidden_before ||
            (last && last->ts == s->ts && !strcmp(last->title, s->title) && !strcmp(last->artist, s->artist))) {
            free_play(s);
            continue;
        }
        h->plays[n++] = *s;
    }
    h->count = n;
    if (n != before) save(p, h);

    ids songs = {0}, records = {0}, performers = {0};
    int group_room = 0;
    for (int i = 0; i < h->count; i++) {
        play *s = &h->plays[i];
        char artist[256], album[256], title[256], key[800];
        fold(artist, sizeof(artist), s->artist);
        fold(album, sizeof(album), s->album);
        fold(title, sizeof(title), s->title);
        snprintf(key, sizeof(key), "%s\x1f%s", artist, title);
        s->song = id_of(&songs, key);
        s->performer = id_of(&performers, artist);
        snprintf(key, sizeof(key), "%s\x1f%s\x1f%s", artist, album, *album ? "" : title);
        s->record = id_of(&records, key);
        if (s->record == h->group_count) {
            if (h->group_count == group_room)
                h->groups = xalloc(h->groups, (size_t)(group_room = group_room ? group_room * 2 : 64) * sizeof(group));
            h->groups[h->group_count++] = (group){xstrdup(s->artist), xstrdup(s->album), xstrdup(s->title)};
        }
    }
    h->song_count = songs.count;
    h->performer_count = performers.count;
    ids_free(&songs); ids_free(&records); ids_free(&performers);
}

void history_clear(y2_program *p, history *h, int64_t now) {
    /* The log may hold plays stamped later than a clock that runs behind. */
    if (h->count && h->plays[0].ts > now && h->plays[0].ts < now + 2 * 86400) now = h->plays[0].ts;
    char text[32];
    int n = snprintf(text, sizeof(text), "%lld", (long long)now);
    y2_save(p, "hidden", text, (size_t)n);
    y2_save(p, "history.log", "", 0);
}
