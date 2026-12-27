/*!
 * @file common.h
 * @brief Common types and data
*/
#ifndef FLAME_COMMON_H
#define FLAME_COMMON_H

#include <stddef.h>

typedef enum {
    FAIL = -1,
    OK = 0,
    LEXER_FAIL = -2,
    PARSER_FAIL = -4,
} status_t;
typedef ssize_t isize;
typedef size_t usize;
typedef char i8;
typedef short i16;
typedef int i32;
typedef long i64;
typedef unsigned char uchar, u8;
typedef unsigned short ushort, u16;
typedef unsigned int uint, u32;
typedef unsigned long ulong, u64;

#endif /* FLAME_COMMON_H */