#ifndef LOG_H
#define LOG_H

#include "base.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#define ANSI_COLOR_RED "\x1b[31m"
#define ANSI_COLOR_GREEN "\x1b[32m"
#define ANSI_COLOR_YELLOW "\x1b[33m"
#define ANSI_COLOR_BLUE "\x1b[34m"
#define ANSI_COLOR_MAGENTA "\x1b[35m"
#define ANSI_COLOR_CYAN "\x1b[36m"
#define ANSI_COLOR_RESET "\x1b[0m"

typedef enum : u8 {
    LOG_DEBUG = 0b00001,
    LOG_INFO = 0b00010,
    LOG_WARN = 0b00100,
    LOG_ERROR = 0b01000,
    LOG_SUCCESS = 0b10000,
} LogLevel;

extern u8 disabled_levels;

void log_message(LogLevel level, const char *format, ...);
void log_disable_level(LogLevel level);

#endif  // LOG_H
