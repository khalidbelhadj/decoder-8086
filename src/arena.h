#ifndef ARENA_H
#define ARENA_H

#include <stdio.h>
#include <stdlib.h>
#include "log.h"

#include "base.h"

#define KiB(n) ((n) << 10)
#define MiB(n) ((n) << 20)
#define GiB(n) ((n) << 30)

typedef struct {
    u64 size;
    u64 capacity;
    u8 *data;
} Arena;

// todo: implement
#define align(size) (size)

Arena arena_create(usize capacity);
void *arena_alloc(Arena *a, usize size);
void arena_free(Arena *a);

#endif  // ARENA_H
