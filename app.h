/* Listening History for Y2Linux. SPDX-License-Identifier: MIT */
#ifndef APP_H
#define APP_H
#include "y2program.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 480
#define H 360

/* ---- util.c ---- */
void *xalloc(void *old, size_t size);
char *xstrdup(const char *s);
void fold(char *to, size_t size, const char *from);    /* lower case, trimmed */
uint64_t hash_str(const char *s);

/* ---- tags.c: what a music file says about itself ---- */
typedef struct {
    char artist[256], album_artist[256], album[256], title[256];
    int64_t art_at;          /* where the embedded picture is in the file, 0: none */
    size_t art_size;
    unsigned char *art_data; /* or the picture itself, when it had to be decoded; free() */
} tags;
bool tags_is_audio(const char *name);
void tags_read(int fd, const char *name, tags *t);
unsigned char *tags_picture(int fd, const tags *t, size_t *size);   /* to free(), or NULL */

/* ---- log.c: the plays ---- */
typedef struct {
    int64_t ts;                       /* UTC seconds */
    const char *artist, *album, *title;
    int duration;
    int song, record, performer;      /* ids: the same for the same thing */
} play;

typedef struct { const char *artist, *album, *title; } group;   /* one cover to find */

typedef struct {
    play *plays; int count, room;     /* newest first */
    group *groups; int group_count;   /* `record` of a play is an index here */
    int song_count, performer_count;
    bool log_found;
    int64_t hidden_before;
} history;

void history_load(y2_program *, history *, int offset_minutes);
void history_clear(y2_program *, history *, int64_t now);

/* ---- art.c: finds and decodes covers on a thread of its own ---- */
#define COVER 180
typedef struct {
    uint32_t pixels[COVER * COVER];
    uint32_t colour;                  /* 0xRRGGBB, the cover's own */
} cover;
void art_start(y2_program *, const group *groups, int count);
void art_stop(void);
void art_rescan(void);
const cover *art_get(int group);      /* NULL: not there (yet); asks for it */
uint64_t art_folder(int group);       /* 0: unknown */
unsigned art_revision(void);          /* changes when something new is ready */
bool art_busy(int *files_read);

/* ---- gfx.c ---- */
enum { F_LIGHT, F_REGULAR, F_BOLD, F_COUNT };
bool gfx_start(y2_program *);
void gfx_clip(int top, int bottom);
void gfx_rect(int x, int y, int w, int h, uint32_t argb);
void gfx_round(float x, float y, float w, float h, float r, uint32_t argb);
void gfx_image(float x, float y, float w, float h, float r, const uint32_t *src, int sw, int sh, int alpha);
void gfx_column(int x, float top, float height, const uint32_t *src, int sx, int alpha, float shade);
void gfx_mirror(int x, float top, float height, float reach, const uint32_t *src, int sx, int alpha);
void gfx_glow(uint32_t *to, float cx, float cy, float radius, uint32_t rgb, int strength);
void gfx_line(float x0, float y0, float x1, float y1, float width, uint32_t rgb);
int gfx_text_width(int font, int size, const char *s);
/* `y` is the middle of the line; cut with "..." beyond `max`. The x after the text. */
int gfx_text(int x, int y, int font, int size, uint32_t argb, const char *s, int max);
#endif
