#ifndef MP_WIDGET_H
#define MP_WIDGET_H

#include "common.h"

// typedef enum {
//     TO_CUTOFF,
//     // TO_ELLIPSIS,
//     // TO_MARQUEE
// } TextOverflowMode;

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

typedef struct
{
    // the characters to write, one cell each
    RichChar chars[MAX_STR_LEN];

    // how many entries of chars are in use
    int length;
} RichTextWidget;

typedef enum
{
    WT_TEXT,
    WT_RICH_TEXT,
} WidgetType;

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

    union {
        TextWidget text;
        RichTextWidget rich_text;
    };
} Widget;

// hash of a widget name, used as the widget key
u32 mp_hash_name(const char* name);

// index of the widget with this key in MP.widgets, -1 if none
int mp_widget_index(u32 key_hash);

// higher z = higher in the stack
void mp_create_widget(const char* name, Widget w);
Widget* mp_get_widget(const char* name);
void mp_delete_widget(const char* name);

// control widget visibility
void mp_show_widget(const char* name);
void mp_hide_widget(const char* name);

// draw a widget to the screen, hidden widgets are skipped
void mp_blit_widget(Widget* w);

#endif // MP_WIDGET_H
