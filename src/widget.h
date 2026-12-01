#ifndef MP_WIDGET_H
#define MP_WIDGET_H

#include "common.h"

typedef enum
{
    WT_TEXT,
    WT_RICH_TEXT,
    WT_SOLID_BLOCK,
    WT_PLAYING_DATA,
    WT_ALBUM_ART,
    WT_QUEUE_LIST,
} WidgetType;

// typedef enum {
//     TO_CUTOFF,
//     // TO_ELLIPSIS,
//     // TO_MARQUEE
// } TextOverflowMode;

// a single line of text with no color formatting
typedef struct
{
    // the text to write
    char text[MAX_STR_LEN];
} TextWidget;

typedef struct
{
    // unicode codepoint drawn in this cell
    uint32_t ch;

    // foreground color of this character
    uintattr_t fg;

    // background color of this character
    uintattr_t bg;
} RichChar;

// a single line of text with color formatting
typedef struct
{
    // the characters to write, one cell each
    RichChar chars[MAX_STR_LEN];

    // how many entries of chars are in use
    int length;
} RichTextWidget;

// a solid rectangle of the same character, fg color, and bg color
typedef struct
{
    RichChar rc;
} SolidBlockWidget;

// a picture drawn in the terminal for the album art of a song
typedef struct
{
    // cells of empty space kept between the art and every edge of the widget
    int padding;
} AlbumArtWidget;

// information about the currently playing song
typedef struct
{
    int unused;
} PlayingDataWidget;

// the list of queued songs
typedef struct
{
    int unused;
} QueueListWidget;

typedef struct
{
    WidgetType type;

    // the hash of the widget's name
    u32 key_hash;

    // defines the rectangle bounds of the widget
    int x;
    int y;
    int w;
    int h;

    // defines the drawing order - higher z drawn last
    int z;

    // is the widget currently visible and interactive?
    bool visible;

    union
    {
        TextWidget text;
        RichTextWidget rich_text;
        SolidBlockWidget solid_block;
        PlayingDataWidget playing_data;
        AlbumArtWidget album_art;
        QueueListWidget queue_list;
    };
} Widget;

// index of the widget with this key in MP.widgets, -1 if none
int mp_widget_index(u32 key_hash);

// higher z = higher in the stack - returns true if success
bool mp_widget_create(const char* name, Widget widget);
Widget* mp_widget_get(const char* name);
void mp_widget_delete(const char* name);

// control widget visibility
void mp_widget_show(const char* name);
void mp_widget_hide(const char* name);

// draw a widget to the screen, hidden widgets are skipped
void mp_widget_blit(Widget* widget);

#endif // MP_WIDGET_H
