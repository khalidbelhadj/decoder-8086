#include "decode.h"

int main(int argc, char **argv) {
    log_disable_level(LOG_DEBUG);

    Arena arena = arena_create(MiB(1));
    if (argc != 2) {
        log_error("Expected 1 argument for the binary file path, got %u", argc - 1);
        exit(EXIT_FAILURE);
    }

    char *file_path = argv[1];

    bool ok = true;
    String result = decode(&arena, file_path, &ok);
    if (!ok) {
        return 1;
    }

    printf("%.*s", string_fmt(result));
    return 0;
}
