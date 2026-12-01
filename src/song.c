#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "mp.h"

void mp_song_tag_get(struct AVFormatContext* fmt, const char* key, char* out)
{
    const AVDictionaryEntry* entry = av_dict_get(fmt->metadata, key, NULL, 0);

    for (u32 i = 0; !entry && i < fmt->nb_streams; i++)
    {
        entry = av_dict_get(fmt->streams[i]->metadata, key, NULL, 0);
    }

    if (entry)
    {
        snprintf(out, MAX_STR_LEN, "%s", entry->value);
    }
}

bool mp_song_load(const char* path)
{
    mp_song_unload(&MP.current_song);

    AVFormatContext* fmt = NULL;

    if (avformat_open_input(&fmt, path, NULL, NULL) < 0)
    {
        exit(95);
        return false;
    }

    if (avformat_find_stream_info(fmt, NULL) < 0)
    {
        avformat_close_input(&fmt);

        exit(93);
        return false;
    }

    Song* song = &MP.current_song;

    snprintf(song->filepath, MAX_STR_LEN, "%s", path);

    mp_song_tag_get(fmt, "title", song->title);
    mp_song_tag_get(fmt, "artist", song->artist);
    mp_song_tag_get(fmt, "album", song->album);

    if (!song->title[0])
    {
        const char* name = strrchr(path, '/');

        snprintf(song->title, MAX_STR_LEN, "%s", name ? name + 1 : path);
    }

    if (fmt->duration != AV_NOPTS_VALUE)
    {
        song->duration = (double)fmt->duration / AV_TIME_BASE;
    }

    for (u32 i = 0; i < fmt->nb_streams; i++)
    {
        if (fmt->streams[i]->disposition & AV_DISPOSITION_ATTACHED_PIC)
        {
            AVPacket* pkt = &fmt->streams[i]->attached_pic;
            int channels = 0;

            song->art_rgb = stbi_load_from_memory(pkt->data, pkt->size, &song->art_w, &song->art_h, &channels, 3);

            if (!song->art_rgb)
            {
                song->art_w = 0;
                song->art_h = 0;
            }

            break;
        }
    }

    avformat_close_input(&fmt);

    return true;
}

void mp_song_unload(Song* song)
{
    if (song->art_rgb)
    {
        stbi_image_free(song->art_rgb);
    }

    memset(song, 0, sizeof(Song));
}
