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

void mp_create_widget(const char* name, Widget w)
{
    u32 key_hash = mp_str_hash(name);

    Widget* copy = malloc(sizeof(Widget));

    if (!copy)
    {
        return;
    }

    *copy = w;
    copy->key_hash = key_hash;

    if (MP.widget_count == MP.widget_capacity)
    {
        int new_cap = MP.widget_capacity ? MP.widget_capacity * 2 : 16;

        Widget** grown = realloc(MP.widgets, sizeof(Widget*) * new_cap);

        if (!grown)
        {
            free(copy);

            return;
        }

        MP.widgets = grown;
        MP.widget_capacity = new_cap;
    }

    if (mp_widget_index(key_hash) >= 0)
    {
        mp_delete_widget(name);
    }

    int pos = MP.widget_count;

    while (pos > 0 && MP.widgets[pos - 1]->z > copy->z)
    {
        MP.widgets[pos] = MP.widgets[pos - 1];

        pos--;
    }

    MP.widgets[pos] = copy;
    MP.widget_count++;
}

Widget* mp_get_widget(const char* name)
{
    int index = mp_widget_index(mp_str_hash(name));

    if (index < 0)
    {
        return NULL;
    }

    return MP.widgets[index];
}

void mp_delete_widget(const char* name)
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

void mp_show_widget(const char* name)
{
    Widget* w = mp_get_widget(name);

    if (w)
    {
        w->visible = true;
    }
}

void mp_hide_widget(const char* name)
{
    Widget* w = mp_get_widget(name);

    if (w)
    {
        w->visible = false;
    }
}

void mp_blit_widget(Widget* w)
{
    if (!w->visible)
    {
        return;
    }

    switch (w->type)
    {
        case WT_TEXT:
        {
            mp_text(w->x, w->y, w->w, w->text.text);

            break;
        }

        case WT_RICH_TEXT:
        {
            int used = 0;

            for (int i = 0; i < w->rich_text.length; i++)
            {
                RichChar* rc = &w->rich_text.chars[i];

                int cw = tb_wcwidth(rc->ch);

                if (cw <= 0)
                {
                    continue;
                }

                if (used + cw > w->w)
                {
                    break;
                }

                tb_set_cell(w->x + used, w->y, rc->ch, rc->fg, rc->bg);

                used += cw;
            }

            break;
        }
    }
}
