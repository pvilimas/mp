#ifndef MUSICPLAYER_H
#define MUSICPLAYER_H

#include "common.h"
#include "song.h"
#include "widget.h"

#define CMD_INPUT_CAPACITY 1024

// global context that contains all app data
typedef struct
{
    // if true, user hit quit or there was maybe some other error
    bool should_quit_asap;

    // current size of the terminal window
    int term_w;
    int term_h;

    // rgb values of the terminal's 16 preset colors
    u32 palette[16];

    // true if the terminal supports 24-bit color
    bool truecolor_enabled;

    // if true, user is typing in the command input textbox
    bool cmd_input_enabled;

    char cmd_input[CMD_INPUT_CAPACITY + 1];
    size_t cmd_input_len;

    // all widgets sorted by z, lowest first
    Widget** widgets;
    int widget_count;
    int widget_capacity;

    // the currently loaded song
    Song current_song;

} MusicPlayer;
extern MusicPlayer MP;

// initialize and quit the music player
void mp_init();
void mp_quit();

// cleanup and signal handlers

// restore the terminal on exit
void mp_shutdown();

// restore the terminal and die on fatal signals
void mp_signal_handler(int sig);

// register mp_signal_handler for every signal that would leave the terminal broken
void mp_signal_init();

// main process

// process inputs and draw one "frame" to the terminal
void mp_advance_frame();

// get color palette data from the terminal
int mp_query_palette(uint32_t* palette, int count);

// get the truecolor if enabled, or the closest match the terminal has
uintattr_t mp_get_color(u32 rgb);

// primitive text drawing

// compute the width of a text string
int mp_text_width(const char* txt);

// draw text at a specific pixel, cutting off at a max width
void mp_text(int x, int y, int max_width, const char* txt);

// same as above with a format string
void mp_printf(int x, int y, int max_width, const char* fmt, ...);

// command line input

// start command mode by pressing ENTER key
void mp_cmd_start();

// drop the command and exit command mode when ESC is pressed
void mp_cmd_quit();

// submit the command when ENTER is pressed while in command mode, then exit
void mp_cmd_submit();

// append a character the user typed to the command line
void mp_cmd_append_char(char c);

// remove a character when BACKSPACE is pressed
void mp_cmd_backspace();

// utils

// height over width of one terminal cell, 2.0 if the terminal doesn't report pixel sizes
double mp_cell_aspect();

#endif // MUSICPLAYER_H
