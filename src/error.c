#include "flame/error.h"
#include <stdio.h>
#include <stdlib.h>

#include "flame/option.h"

[[noreturn]] void error(
    const char* msg,
    const char* str,
    usize line,
    usize col,
    usize prefixlength
) {
    printf("\x1b[1;31m" "[Error] at %s:%zu:%zu:\x1b[0;31m %s\n" "\x1b[0m",
                                         getfilename(), line + 1, col + 1, msg);
    if (str) {
        int digits = snprintf(NULL, 0, "%zu", line);
        printf("\x1b[0;33m%*zu |\x1b[0m %.*s\n", digits + 1, line + 1, (int) (col + prefixlength), str);
        printf("\x1b[%dC\x1b[1;35m", digits + 4 + (int) col);
        // printf("\x1b[A\x1b[0m\x1b[B");
        for (int i = 0; i < prefixlength; i++) {
            printf("~");
            
        }
        printf("^\x1b[0m\n");
    }
    exit(1);
}