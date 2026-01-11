#include "arena.h"

Arena arena_create(usize capacity) {
    Arena a = {0};
    usize aligned_capacity = align(capacity);
    a.data = (u8 *)malloc(aligned_capacity);
    if (!a.data) {
        log_message(LOG_ERROR, "Failed to allocated memory");
        exit(EXIT_FAILURE);
    }
    a.capacity = aligned_capacity;
    return a;
}

void *arena_alloc(Arena *a, usize size) {
    if (size == 0) return NULL;

    if (a->size + size > a->capacity) {
        log_message(LOG_ERROR, "Arena out of memory");
        exit(EXIT_FAILURE);
    }

    usize aligned_size = align(size);

    void *ptr = a->data + a->size;
    a->size += aligned_size;
    return ptr;
}

void arena_free(Arena *a) {
    free(a->data);
    a->data = NULL;
    a->size = 0;
    a->capacity = 0;
}
