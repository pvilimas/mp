#ifndef MP_COMMON_H
#define MP_COMMON_H

#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// TUI library
#define TB_OPT_ATTR_W 32
#include "termbox2.h"

// minimum terminal window size for it to not say "too small"
#define MIN_WIDTH 40
#define MIN_HEIGHT 10

// the longest possible length of a single string
#define MAX_STR_LEN 1024

// type aliases
typedef int8_t      s8;
typedef int16_t     s16;
typedef int32_t     s32;
typedef int64_t     s64;

typedef uint8_t     u8;
typedef uint16_t    u16;
typedef uint32_t    u32;
typedef uint64_t    u64;

typedef float       f32;
typedef double      f64;

u32 mp_str_hash(const char* str);

#endif // MP_COMMON_H
