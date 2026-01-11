#include "log.h"
#include <stdlib.h>

u8 disabled_levels;

void log_message(LogLevel level, const char *format, ...) {
    if (level & disabled_levels) {
        return;
    }

    va_list args;
    va_start(args, format);
    usize length = vsnprintf(NULL, 0, format, args);
    va_end(args);
    u8 data[1024];

    if (length >= sizeof(data) / sizeof(u8)) {
        length = sizeof(data) - 1;
    }

    va_start(args, format);
    vsnprintf((char *)data, length + 1, format, args);
    va_end(args);

    switch (level) {
        case LOG_DEBUG:
            fprintf(stdout, "[debug] %s\n", data);
            break;
        case LOG_INFO:
            fprintf(stdout, "[info] %s\n", data);
            break;
        case LOG_WARN:
            fprintf(stdout, ANSI_COLOR_YELLOW "[warn] %s\n" ANSI_COLOR_RESET,
                    data);
            break;
        case LOG_ERROR:
            fprintf(stderr, ANSI_COLOR_RED "[error] %s\n" ANSI_COLOR_RESET,
                    data);
            break;
        case LOG_SUCCESS:
            fprintf(stderr, ANSI_COLOR_GREEN "[success] %s\n" ANSI_COLOR_RESET,
                    data);
            break;
    }
}

void log_disable_level(LogLevel level) { disabled_levels |= level; }
