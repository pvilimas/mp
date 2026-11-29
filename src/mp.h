#ifndef MUSICPLAYER_H
#define MUSICPLAYER_H

#include "common.h"
#include "widget.h"

// global context that contains all app data
typedef struct
{

    // if true, user hit quit or there was maybe some other error
    bool should_quit_asap;

    // current size of the terminal window
    int term_w;
    int term_h;

    // all widgets sorted by z, lowest first
    Widget** widgets;
    int widget_count;
    int widget_capacity;

} MusicPlayer;
extern MusicPlayer MP;

// initialize and quit the music player
void mp_init();
void mp_quit();

// process inputs and draw one "frame" to the terminal
void mp_advance_frame();

// primitive text drawing

// draw text at a specific pixel, cutting off at a max width
void mp_text(int x, int y, int max_width, const char* txt);

// same as above with a format string
void mp_printf(int x, int y, int max_width, const char* fmt, ...);

// widget controls

// index of widget with this key in MP.widgets, -1 if none
int mp_widget_index(u32 key_hash);

// higher z = higher in the stack
void mp_create_widget(const char* name, Widget w);
Widget* mp_get_widget(const char* name);
void mp_delete_widget(const char* name);

// control widget visibility
void mp_show_widget(const char* name);
void mp_hide_widget(const char* name);

// higher z = higher in the stack
void mp_create_widget(const char* name, Widget w);
Widget* mp_get_widget(const char* name);
void mp_delete_widget(const char* name);

// control widget visibility
void mp_show_widget(const char* name);
void mp_hide_widget(const char* name);

// draw the widget to the screen (does nothing when hidden)
void mp_blit_widget(Widget* w);

#endif // MUSICPLAYER_H
