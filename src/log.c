#include "log.h"
#include <stdlib.h>

u8 disabled_levels;

void log_disable_level(LogLevel level) { disabled_levels |= level; }

void vlog_message(LogLevel level, const char *format, va_list args) {
    if (level & disabled_levels) {
        return;
    }

    va_list args_copy;
    va_copy(args_copy, args);
    usize length = vsnprintf(NULL, 0, format, args_copy);
    va_end(args_copy);

    u8 data[1024];
    if (length >= sizeof(data) / sizeof(u8)) {
        length = sizeof(data) - 1;
    }

    vsnprintf((char *)data, length + 1, format, args);

    switch (level) {
        case LOG_DEBUG:
            fprintf(stdout, ANSI_COLOR_GREY "[debug] %s\n" ANSI_COLOR_RESET, data);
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

void log_debug(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vlog_message(LOG_DEBUG, format, args);
    va_end(args);
}

void log_info(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vlog_message(LOG_INFO, format, args);
    va_end(args);
}

void log_warn(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vlog_message(LOG_WARN, format, args);
    va_end(args);
}

void log_error(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vlog_message(LOG_ERROR, format, args);
    va_end(args);
}

void log_success(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vlog_message(LOG_SUCCESS, format, args);
    va_end(args);
}
