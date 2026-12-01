#include "mp.h"

int mp_widget_index(u32 key_hash)
{
    for (int i = 0; i < MP.widget_count; i++)
    {
        if (MP.widgets[i]->key_hash == key_hash)
        {
            return i;
        }
    }

    return -1;
}

bool mp_widget_create(const char* name, Widget widget)
{
    if (!name)
    {
        return false;
    }

    u32 key_hash = mp_str_hash(name);

    Widget* copy = malloc(sizeof(Widget));

    if (!copy)
    {
        return false;
    }

    *copy = widget;
    copy->key_hash = key_hash;

    if (MP.widget_count == MP.widget_capacity)
    {
        int new_cap = MP.widget_capacity ? MP.widget_capacity * 2 : 16;

        Widget** grown = realloc(MP.widgets, sizeof(Widget*) * new_cap);

        if (!grown)
        {
            free(copy);
            return false;
        }

        MP.widgets = grown;
        MP.widget_capacity = new_cap;
    }

    if (mp_widget_index(key_hash) >= 0)
    {
        mp_widget_delete(name);
    }

    int pos = MP.widget_count;
    while (pos > 0 && MP.widgets[pos - 1]->z > copy->z)
    {
        MP.widgets[pos] = MP.widgets[pos - 1];
        pos--;
    }

    MP.widgets[pos] = copy;
    MP.widget_count++;
    return true;
}

Widget* mp_widget_get(const char* name)
{
    int index = mp_widget_index(mp_str_hash(name));

    if (index < 0)
    {
        return NULL;
    }

    return MP.widgets[index];
}

void mp_widget_delete(const char* name)
{
    int index = mp_widget_index(mp_str_hash(name));

    if (index < 0)
    {
        return;
    }

    free(MP.widgets[index]);

    for (int i = index; i < MP.widget_count - 1; i++)
    {
        MP.widgets[i] = MP.widgets[i + 1];
    }

    MP.widget_count--;
}

void mp_widget_show(const char* name)
{
    Widget* w = mp_widget_get(name);

    if (w)
    {
        w->visible = true;
    }
}

void mp_widget_hide(const char* name)
{
    Widget* w = mp_widget_get(name);

    if (w)
    {
        w->visible = false;
    }
}

void mp_widget_blit(Widget* widget)
{
    if (!widget->visible)
    {
        return;
    }

    switch (widget->type)
    {
        case WT_TEXT:
        {
            mp_text(widget->x, widget->y, widget->w, widget->text.text);

            break;
        }

        case WT_RICH_TEXT:
        {
            int used = 0;

            for (int i = 0; i < widget->rich_text.length; i++)
            {
                RichChar* rc = &widget->rich_text.chars[i];

                int cw = tb_wcwidth(rc->ch);
                if (cw <= 0)
                {
                    continue;
                }

                if (used + cw > widget->w)
                {
                    break;
                }

                tb_set_cell(widget->x + used, widget->y, rc->ch, rc->fg, rc->bg);
                used += cw;
            }

            break;
        }

        case WT_SOLID_BLOCK:
        {
            for (int i = 0; i < widget->w; i++)
            {
                for (int j = 0; j < widget->h; j++)
                {
                    tb_set_cell(widget->x + i, widget->y + j,
                                widget->solid_block.rc.ch,
                                widget->solid_block.rc.fg,
                                widget->solid_block.rc.bg);
                }
            }

            break;
        }

        case WT_PLAYING_DATA:
        {
            const char* lines[3] = { MP.current_song.title, MP.current_song.artist, MP.current_song.album };
            int top = widget->y + (widget->h - 3) / 2;
            for (int i = 0; i < 3; i++)
            {
                int x = widget->x + (widget->w - mp_text_width(lines[i])) / 2;
                if (x < widget->x)
                {
                    x = widget->x;
                }
                mp_text(x, top + i, widget->w, lines[i]);
            }

            break;
        }

        case WT_ALBUM_ART:
        {
            Song* song = &MP.current_song;

            if (!song->art_rgb)
            {
                break;
            }

            int pad = widget->album_art.padding;
            int avail_w = widget->w - 2 * pad - 2;
            int avail_h = widget->h - 2 * pad - 2;
            double aspect = mp_cell_aspect();

            int cols = avail_w;
            int rows = (int)(cols / aspect);

            if (rows > avail_h)
            {
                rows = avail_h;
                cols = (int)(rows * aspect);
            }

            if (cols < 2 || rows < 1)
            {
                break;
            }

            int grid_h = rows * 2;
            int frame_w = cols + 2;
            int frame_h = rows + 2;
            int fx = widget->x + (widget->w - frame_w) / 2;
            int fy = widget->y + (widget->h - frame_h) / 2;
            int x0 = fx + 1;
            int y0 = fy + 1;

            uintattr_t gray = mp_get_color(0x808080);

            for (int cx = 0; cx < frame_w; cx++)
            {
                tb_set_cell(fx + cx, fy, 0x2584, gray, TB_DEFAULT);
                tb_set_cell(fx + cx, fy + frame_h - 1, 0x2580, gray, TB_DEFAULT);
            }

            for (int cy = 1; cy < frame_h - 1; cy++)
            {
                tb_set_cell(fx, fy + cy, 0x2588, gray, gray);
                tb_set_cell(fx + frame_w - 1, fy + cy, 0x2588, gray, gray);
            }

            int side = song->art_w < song->art_h ? song->art_w : song->art_h;
            int ox = (song->art_w - side) / 2;
            int oy = (song->art_h - side) / 2;

            for (int cy = 0; cy < rows; cy++)
            {
                for (int cx = 0; cx < cols; cx++)
                {
                    u32 colors[2];

                    for (int half = 0; half < 2; half++)
                    {
                        int gy = cy * 2 + half;

                        int sx0 = ox + cx * side / cols;
                        int sx1 = ox + (cx + 1) * side / cols;
                        int sy0 = oy + gy * side / grid_h;
                        int sy1 = oy + (gy + 1) * side / grid_h;

                        if (sx1 <= sx0)
                        {
                            sx1 = sx0 + 1;
                        }

                        if (sy1 <= sy0)
                        {
                            sy1 = sy0 + 1;
                        }

                        u32 r = 0;
                        u32 g = 0;
                        u32 b = 0;
                        u32 n = 0;

                        for (int sy = sy0; sy < sy1; sy++)
                        {
                            for (int sx = sx0; sx < sx1; sx++)
                            {
                                unsigned char* p = song->art_rgb + (sy * song->art_w + sx) * 3;

                                r += p[0];
                                g += p[1];
                                b += p[2];
                                n++;
                            }
                        }

                        colors[half] = ((r / n) << 16) | ((g / n) << 8) | (b / n);
                    }

                    tb_set_cell(x0 + cx, y0 + cy, 0x2580, mp_get_color(colors[0]), mp_get_color(colors[1]));
                }
            }

            break;
        }

        case WT_QUEUE_LIST:
        {
            if (widget->w < 2 || widget->h < 2)
            {
                break;
            }

            uintattr_t gray = mp_get_color(0x808080);

            int x1 = widget->x + widget->w - 1;
            int y1 = widget->y + widget->h - 1;

            for (int cx = widget->x + 1; cx < x1; cx++)
            {
                tb_set_cell(cx, widget->y, 0x2500, gray, TB_DEFAULT);
                tb_set_cell(cx, y1, 0x2500, gray, TB_DEFAULT);
            }

            for (int cy = widget->y + 1; cy < y1; cy++)
            {
                tb_set_cell(widget->x, cy, 0x2502, gray, TB_DEFAULT);
                tb_set_cell(x1, cy, 0x2502, gray, TB_DEFAULT);
            }

            tb_set_cell(widget->x, widget->y, 0x250C, gray, TB_DEFAULT);
            tb_set_cell(x1, widget->y, 0x2510, gray, TB_DEFAULT);
            tb_set_cell(widget->x, y1, 0x2514, gray, TB_DEFAULT);
            tb_set_cell(x1, y1, 0x2518, gray, TB_DEFAULT);

            break;
        }

        default: break;
    }
}
