#include "util.h"
#include <execinfo.h>

byte byte_array_read(ByteArray array, usize offset) {
    if (offset >= array.size) {
        log_error("Index %zu out of bounds for array of size %zu", offset,
                  array.size);
        whereami;
        exit(EXIT_FAILURE);
    }

    return array.data[offset];
}

byte byte_array_read_safe(ByteArray array, usize offset, bool *ok) {
    if (offset >= array.size) {
        log_error("Index %zu out of bounds for array of size %zu", offset,
                  array.size);
        whereami;
        *ok = false;
        return 0;
    }

    return array.data[offset];
}

ByteArray read_entire_file(Arena *arena, const char *file_path) {
    FILE *file = fopen(file_path, "r");

    if (file == NULL) {
        log_error("Couldn't open file: %s", strerror(errno));
        return (ByteArray){.data = NULL, .size = 0};
    }

    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    rewind(file);

    byte *buffer = (byte *)arena_alloc(arena, sizeof(byte) * (length + 1));
    if (buffer == NULL) {
        log_error("memory finished lol");
        return (ByteArray){.data = NULL, .size = 0};
    }

    size_t bytes_read = fread(buffer, sizeof(char), length, file);
    buffer[bytes_read] = '\0';

    return (ByteArray){.data = buffer, .size = bytes_read};
}

void print_bin(const byte c) {
    for (int i = 7; i >= 0; --i) {
        printf("%d", c >> i & 0x1);
    }
    printf("\n");
}
