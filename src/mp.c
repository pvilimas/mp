#include "mp.h"

#define TB_IMPL
#include "termbox2.h"

void mp_init()
{
    MP.should_quit_asap = false;
    av_log_set_level(AV_LOG_QUIET);

    // init color palettes, grab color data from terminal

    static const u32 default_palette[16] =
    {
        0x000000, 0xcd0000, 0x00cd00, 0xcdcd00,
        0x0000ee, 0xcd00cd, 0x00cdcd, 0xe5e5e5,
        0x7f7f7f, 0xff0000, 0x00ff00, 0xffff00,
        0x5c5cff, 0xff00ff, 0x00ffff, 0xffffff
    };

    memcpy(MP.palette, default_palette, sizeof(MP.palette));
    mp_query_palette(MP.palette, 16);

    const char* colorterm = getenv("COLORTERM");
    MP.truecolor_enabled = colorterm
        && (strstr(colorterm, "truecolor")
            || strstr(colorterm, "24bit"));

    if (tb_init() != TB_OK)
    {
        exit(1);
    }

    // init signal handlers
    atexit(mp_quit);
    mp_signal_init();

    // select correct color mode for the terminal
    tb_set_input_mode(TB_INPUT_ESC | TB_INPUT_MOUSE);
    if (MP.truecolor_enabled)
    {
        tb_set_output_mode(TB_OUTPUT_TRUECOLOR);
    }
    else
    {
        tb_set_output_mode(TB_OUTPUT_256);
    }

    // init the widgets

    static const char* parts[3] = {"[ ", "musicplayer", " ]"};
    static const uintattr_t colors[3] = {0x808080, 0xffffff, 0x808080};

    Widget small_label = {0};
    small_label.type = WT_RICH_TEXT;
    small_label.w = 80;
    small_label.h = 1;

    RichTextWidget* rt = &small_label.rich_text;
    for (int p = 0; p < 3; p++)
    {
        for (int i = 0; parts[p][i]; i++)
        {
            rt->chars[rt->length].ch = parts[p][i];
            rt->chars[rt->length].fg = colors[p];
            rt->chars[rt->length].bg = TB_DEFAULT;
            rt->length++;
        }
    }

    mp_widget_create("small_label", small_label);

    Widget playing_data = {0};
    playing_data.type = WT_PLAYING_DATA;
    playing_data.w = 80;
    playing_data.h = 2;
    mp_widget_create("playing_data", playing_data);

    Widget art = { .type = WT_ALBUM_ART, .z = 0, .visible = true };
    art.album_art.padding = 2;
    mp_widget_create("album_art", art);

    Widget queue = { .type = WT_QUEUE_LIST, .z = 0, .visible = true };
    mp_widget_create("queue_list", queue);

    // load a test song

    if (!mp_song_load("/home/paul/Music/.music/.share/Kanye West, The Game - Crack Music.m4a"))
    {
        exit(99);
    }
}

void mp_quit()
{
    tb_shutdown();
}

void mp_signal_handler(int sig)
{
    tb_shutdown();
    raise(sig);
}

void mp_signal_init()
{
    static const int sigs[] = { SIGINT, SIGTERM, SIGHUP, SIGQUIT, SIGSEGV, SIGABRT, SIGBUS, SIGFPE, SIGILL };

    struct sigaction sa;

    memset(&sa, 0, sizeof(sa));
    sigemptyset(&sa.sa_mask);

    sa.sa_handler = mp_signal_handler;
    sa.sa_flags = SA_RESETHAND;

    for (u32 i = 0; i < sizeof(sigs) / sizeof(sigs[0]); i++)
    {
        sigaction(sigs[i], &sa, NULL);
    }
}

void mp_advance_frame()
{
    // update window size
    MP.term_w = tb_width();
    MP.term_h = tb_height() - 1; // for the command line

    struct tb_event ev;

    tb_clear();

    // rescale widgets to window and update them

    Widget* small_label = mp_widget_get("small_label");
    small_label->x = MP.term_w / 2;
    small_label->y = MP.term_h / 2;

    if (MP.term_w >= MIN_WIDTH && MP.term_h >= MIN_HEIGHT)
    {
        mp_widget_hide("small_label");
        mp_widget_show("playing_data");
    }
    else
    {
        mp_widget_show("small_label");
        mp_widget_hide("playing_data");
    }

    Widget* pdata = mp_widget_get("playing_data");
    pdata->x = MP.term_w / 3;
    pdata->y = 0.75 * MP.term_h;
    pdata->w = MP.term_w - pdata->x;
    pdata->h = MP.term_h - pdata->y;

    Widget* art = mp_widget_get("album_art");
    art->x = MP.term_w / 3;
    art->y = 0;
    art->w = MP.term_w - art->x;
    art->h = 0.75 * MP.term_h;

    Widget* queue = mp_widget_get("queue_list");
    queue->x = 0;
    queue->y = 0;
    queue->w = MP.term_w / 3;
    queue->h = MP.term_h;

    // draw all widgets to the screen
    for (int i = 0; i < MP.widget_count; i++)
    {
        mp_widget_blit(MP.widgets[i]);
    }

    // draw the input box
    uintattr_t input_fg = TB_DEFAULT;

    if (!MP.cmd_input_enabled)
    {
        input_fg = mp_get_color(0x808080);
    }

    tb_printf(0, MP.term_h, input_fg, TB_DEFAULT, "> %s", MP.cmd_input);

    if (MP.cmd_input_enabled)
    {
        int cursor_x = 2 + MP.cmd_input_len;

        if (cursor_x > MP.term_w - 1)
        {
            cursor_x = MP.term_w - 1;
        }

        tb_set_cursor(cursor_x, MP.term_h);
    }
    else
    {
        tb_hide_cursor();
    }

    tb_present();

    tb_poll_event(&ev);

    if (ev.type == TB_EVENT_KEY)
    {
        if (MP.cmd_input_enabled)
        {
            if (ev.key == TB_KEY_ESC)
            {
                mp_cmd_quit();
            }
            else if (ev.key == TB_KEY_ENTER)
            {
                mp_cmd_submit();
            }
            else if (ev.key == TB_KEY_BACKSPACE || ev.key == TB_KEY_BACKSPACE2)
            {
                mp_cmd_backspace();
            }
            else if (ev.ch >= 32 && ev.ch < 127)
            {
                mp_cmd_append_char((char)ev.ch);
            }
        }
        else
        {
            if (ev.key == TB_KEY_ENTER)
            {
                mp_cmd_start();
            }
        }
    }

    tb_clear();
}

int mp_query_palette(uint32_t* palette, int count)
{
    int fd = open("/dev/tty", O_RDWR);
    if (fd < 0)
    {
        return 0;
    }

    struct termios old_tios;
    if (tcgetattr(fd, &old_tios))
    {
        close(fd);
        return 0;
    }

    struct termios raw = old_tios;
    cfmakeraw(&raw);
    tcsetattr(fd, TCSANOW, &raw);
    tcflush(fd, TCIFLUSH);

    for (int i = 0; i < count; i++)
    {
        char query[32];
        int len = snprintf(query, sizeof(query), "\033]4;%d;?\033\\", i);
        if (write(fd, query, len) < 0)
        {
            break;
        }
    }

    char buf[4096];
    int used = 0;

    struct pollfd pfd = {fd, POLLIN, 0};

    while (used < (int)sizeof(buf) - 1 && poll(&pfd, 1, 100) > 0)
    {
        int n = (int)read(fd, buf + used, sizeof(buf) - 1 - used);

        if (n <= 0)
        {
            break;
        }

        used += n;
    }

    buf[used] = 0;

    int found = 0;
    char* p = buf;

    while ((p = strstr(p, "\033]4;")))
    {
        p += 4;

        int index = atoi(p);
        char* rgb = strstr(p, "rgb:");
        if (!rgb)
        {
            break;
        }

        rgb += 4;

        unsigned long parts[3] = {0, 0, 0};
        int ok = 1;
        for (int c = 0; c < 3; c++)
        {
            char* end;
            unsigned long v = strtoul(rgb, &end, 16);
            int digits = (int)(end - rgb);
            if (digits < 1 || digits > 4)
            {
                ok = 0;
                break;
            }

            if (digits == 1)
            {
                v *= 17;
            }
            else if (digits == 3)
            {
                v >>= 4;
            }
            else if (digits == 4)
            {
                v >>= 8;
            }

            parts[c] = v;
            rgb = end;

            if (*rgb == '/')
            {
                rgb++;
            }
        }

        if (ok && index >= 0 && index < count)
        {
            palette[index] = (uint32_t)((parts[0] << 16) | (parts[1] << 8) | parts[2]);
            found++;
        }

        p = rgb;
    }

    tcsetattr(fd, TCSANOW, &old_tios);
    close(fd);
    return found;
}

uintattr_t mp_get_color(u32 rgb)
{
    rgb &= 0xffffff;

    if (MP.truecolor_enabled)
    {
        if (!rgb)
        {
            return TB_HI_BLACK;
        }

        return rgb;
    }

    static const int levels[6] = {0, 95, 135, 175, 215, 255};

    int r = (rgb >> 16) & 0xff;
    int g = (rgb >> 8) & 0xff;
    int b = rgb & 0xff;

    int best = 0;
    int best_dist = 0x7fffffff;

    for (int i = 0; i < 256; i++)
    {
        u32 entry;

        if (i < 16)
        {
            entry = MP.palette[i];
        }
        else if (i < 232)
        {
            int n = i - 16;

            entry = ((u32)levels[n / 36] << 16) | ((u32)levels[(n / 6) % 6] << 8) | (u32)levels[n % 6];
        }
        else
        {
            u32 v = 8 + 10 * (i - 232);

            entry = (v << 16) | (v << 8) | v;
        }

        int er = (entry >> 16) & 0xff;
        int eg = (entry >> 8) & 0xff;
        int eb = entry & 0xff;

        int rmean = (r + er) / 2;
        int dr = r - er;
        int dg = g - eg;
        int db = b - eb;

        int dist = (((512 + rmean) * dr * dr) >> 8) + 4 * dg * dg + (((767 - rmean) * db * db) >> 8);

        if (dist < best_dist)
        {
            best_dist = dist;
            best = i;
        }
    }

    if (!best)
    {
        return TB_HI_BLACK;
    }

    return (uintattr_t)best;
}

void mp_text(int x, int y, int max_width, const char* txt)
{
    int used = 0;
    while (*txt)
    {
        uint32_t cp;
        int len = tb_utf8_char_to_unicode(&cp, txt);
        if (len <= 0)
        {
            break;
        }

        txt += len;

        int cw = tb_wcwidth(cp);
        if (cw <= 0)
        {
            continue;
        }

        if (used + cw > max_width)
        {
            break;
        }

        tb_set_cell(x + used, y, cp, TB_DEFAULT, TB_DEFAULT);
        used += cw;
    }
}

int mp_text_width(const char* txt)
{
    int total = 0;

    while (*txt)
    {
        uint32_t cp;

        int len = tb_utf8_char_to_unicode(&cp, txt);

        if (len <= 0)
        {
            break;
        }

        txt += len;

        int cw = tb_wcwidth(cp);

        if (cw > 0)
        {
            total += cw;
        }
    }

    return total;
}

void mp_printf(int x, int y, int max_width, const char* fmt, ...)
{
    static char buf[MAX_STR_LEN];
    va_list args;

    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    mp_text(x, y, max_width, buf);
}

void mp_cmd_start()
{
    MP.cmd_input_enabled = true;
}

void mp_cmd_quit()
{
    MP.cmd_input_enabled = false;
}

void mp_cmd_submit()
{
    // eval the command
    if (!strcmp(MP.cmd_input, "quit"))
    {
        MP.should_quit_asap = true;
    }
    // else if ...

    mp_cmd_quit();
    memset(MP.cmd_input, '\0', CMD_INPUT_CAPACITY + 1);
    MP.cmd_input_len = 0;
}

void mp_cmd_append_char(char c)
{
    if (MP.cmd_input_len < CMD_INPUT_CAPACITY)
    {
        MP.cmd_input[MP.cmd_input_len] = c;
        MP.cmd_input_len += 1;
    }
}

void mp_cmd_backspace()
{
    if (MP.cmd_input_len > 0)
    {
        MP.cmd_input_len -= 1;
        MP.cmd_input[MP.cmd_input_len] = '\0';
    }
}

double mp_cell_aspect()
{
    struct winsize ws;

    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col && ws.ws_row && ws.ws_xpixel && ws.ws_ypixel)
    {
        double cw = (double)ws.ws_xpixel / ws.ws_col;
        double ch = (double)ws.ws_ypixel / ws.ws_row;

        return ch / cw;
    }

    return 2.0;
}
