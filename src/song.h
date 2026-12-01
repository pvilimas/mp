#ifndef MP_SONG_H
#define MP_SONG_H

#include "common.h"

typedef struct
{
    char filepath[MAX_STR_LEN];

    // all supported metadata
    char title[MAX_STR_LEN];
    char artist[MAX_STR_LEN];
    char album[MAX_STR_LEN];
    // char genre[MAX_STR_LEN];

    // song length in seconds
    double duration;

    // decoded album art as rgb pixels, NULL if there is none
    unsigned char* art_rgb;
    int art_w;
    int art_h;

} Song;

// copy a metadata tag from the container or its streams into out
void mp_song_tag_get(struct AVFormatContext* fmt, const char* key, char* out);

// load a song's decoder, tags and art, replacing the current song
bool mp_song_load(const char* path);

// close a song's decoder, free its art and clear it
void mp_song_unload(Song* song);

#endif // MP_SONG_H
