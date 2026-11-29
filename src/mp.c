#include "mp.h"

#define TB_IMPL
#include "termbox2.h"

void mp_init()
{
    MP.should_quit_asap = false;

    if (tb_init() != TB_OK)
    {
        exit(1);
    }

    tb_set_input_mode(TB_INPUT_ESC | TB_INPUT_MOUSE);
    tb_set_output_mode(TB_OUTPUT_TRUECOLOR);

    Widget size_label = {0};
    size_label.type = WT_TEXT;
    size_label.w = 80;
    size_label.h = 1;
    mp_create_widget("size_label", size_label);

    static const char* parts[3] = {"[ ", "musicplayer", " ]"};
    static const uintattr_t colors[3] = {0x808080, 0xffffff, 0x808080};

    Widget small_label = {0};
    small_label.type = WT_RICH_TEXT;
    small_label.w = 80;
    small_label.h = 1;

    RichTextWidget* rich = &small_label.rich_text;

    for (int p = 0; p < 3; p++)
    {
        for (int i = 0; parts[p][i]; i++)
        {
            rich->chars[rich->length].ch = parts[p][i];
            rich->chars[rich->length].fg = colors[p];
            rich->chars[rich->length].bg = TB_DEFAULT;
            rich->length++;
        }
    }

    mp_create_widget("small_label", small_label);
}

void mp_quit()
{
    tb_shutdown();
}

void mp_advance_frame()
{
    // update window size
    MP.term_w = tb_width();
    MP.term_h = tb_height();

    struct tb_event ev;

    tb_clear();

    Widget* size_label = mp_get_widget("size_label");
    size_label->x = MP.term_w / 2;
    size_label->y = MP.term_h / 2;
    snprintf(size_label->text.text, MAX_STR_LEN, "mp : %d x %d", MP.term_w, MP.term_h);

    Widget* small_label = mp_get_widget("small_label");
    small_label->x = MP.term_w / 2;
    small_label->y = MP.term_h / 2;

    if (MP.term_w >= MIN_WIDTH && MP.term_h >= MIN_HEIGHT)
    {
        mp_show_widget("size_label");
        mp_hide_widget("small_label");
    }
    else
    {
        mp_hide_widget("size_label");
        mp_show_widget("small_label");
    }

    for (int i = 0; i < MP.widget_count; i++)
    {
        mp_blit_widget(MP.widgets[i]);
    }

    tb_present();

    tb_poll_event(&ev);

    if (ev.type == TB_EVENT_KEY && ev.ch == 'q')
    {
        MP.should_quit_asap = true;
    }

    tb_clear();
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

void mp_printf(int x, int y, int max_width, const char* fmt, ...)
{
    static char buf[MAX_STR_LEN];
    va_list args;

    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    mp_text(x, y, max_width, buf);
}
