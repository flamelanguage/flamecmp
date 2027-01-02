#ifndef FLAME_ERROR_H
#define FLAME_ERROR_H

#include "flame/common.h"
//nothing

[[noreturn]] void error(const char* msg, const char* str, usize line, usize col, usize prefixlen);

#endif /*FLAME_ERROR_H*/