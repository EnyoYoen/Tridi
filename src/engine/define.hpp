#pragma once

#include <cstdint>

#define TRIDI_VERSION_MAJOR 1
#define TRIDI_VERSION_MINOR 0
#define TRIDI_VERSION_PATCH 0
#define TRIDI_VERSION_STRING "1.0.0"

typedef uint8_t  u8;
typedef int8_t   i8;
typedef uint16_t u16;
typedef int16_t  i16;
typedef uint32_t u32;
typedef int32_t  i32;
typedef uint64_t u64;
typedef int64_t  i64;
#if defined(__SIZEOF_INT128__)
typedef __uint128_t u128;
typedef __int128_t i128;
#endif

typedef float       f32;
typedef double      f64;
typedef long double f128;