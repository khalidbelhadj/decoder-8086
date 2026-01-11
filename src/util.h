#ifndef UTIL_H
#define UTIL_H

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <stdbool.h>
#include <assert.h>
#include "arena.h"

#define parity(byte) __builtin_parity(byte)
#define unreachable                                                   \
    log_message(LOG_ERROR,                                            \
                "Unreachable reached in function '%s' in file %s:%u", \
                __FUNCTION__, __FILE__, __LINE__);

#define log_assert(condition, format, ...)                                \
    do {                                                                  \
        if (!(condition)) {                                               \
            log_message(                                                  \
                LOG_ERROR,                                                \
                "Assert reached in function '%s' in file %s:%u: " format, \
                __FUNCTION__, __FILE__, __LINE__, ##__VA_ARGS__);         \
            exit(EXIT_FAILURE);                                           \
        }                                                                 \
    } while (0);

#define todo                                                              \
    log_message(LOG_ERROR, "Todo reached in function '%s' in file %s:%u", \
                __FUNCTION__, __FILE__, __LINE__);

#define array_len(arr) (sizeof(arr) / sizeof(arr[0]))

typedef struct {
    byte *data;
    usize size;
} ByteArray;

byte byte_array_read(ByteArray array, usize offset);
ByteArray read_entire_file(Arena *arena, const char *file_path);
void print_bin(const byte c);

#endif  // UTIL_H
