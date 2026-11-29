#include "common.h"

u32 mp_str_hash(const char* str)
{
    u32 hash = 2166136261u;
    while (*str)
    {
        hash ^= (u32)(unsigned char)*str;
        hash *= 16777619u;
        str++;
    }

    return hash;
}
