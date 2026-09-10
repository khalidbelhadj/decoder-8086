#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <stdbool.h>
#include <assert.h>
#include "strings.h"
#include "types.h"
#include "arena.h"
#include "util.h"

String decode(Arena *arena, char *file_path, bool *ok);

#endif // DECODE_H
