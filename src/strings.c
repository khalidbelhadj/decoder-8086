#include "strings.h"
#include "util.h"

void string_list_append(Arena *arena, StringList *sl, String s) {
    if (s.length == 0) return;
    StringListNode *node =
        (StringListNode *)arena_alloc(arena, sizeof(StringListNode));
    *node = (StringListNode){.str = s, .next = NULL};
    if (sl->tail == NULL) {
        log_assert(sl->head == NULL, "Invalid state of string list");
        sl->head = node;
        sl->tail = node;
    } else {
        sl->tail->next = node;
        sl->tail = node;
    }
}

void string_list_prepend(Arena *arena, StringList *sl, String s) {
    if (s.length == 0) return;
    StringListNode *node =
        (StringListNode *)arena_alloc(arena, sizeof(StringListNode));
    *node = (StringListNode){.str = s, .next = NULL};
    if (sl->head == NULL) {
        log_assert(sl->head == NULL, "Invalid state of string list");
        sl->head = node;
        sl->tail = node;
    } else {
        node->next = sl->head;
        sl->head = node;
    }
}

String string_list_join(Arena *arena, StringList sl) {
    u8 *str = NULL;
    u64 total_length = 0;
    StringListNode *node = sl.head;
    while (node != NULL) {
        total_length += node->str.length;
        node = node->next;
    }

    str = (u8 *)arena_alloc(arena, total_length + 1);

    u64 offset = 0;
    node = sl.head;
    while (node != NULL) {
        memcpy(str + offset, node->str.str, node->str.length);
        offset += node->str.length;
        node = node->next;
    }

    return (String){
        .str = str,
        .length = total_length,
    };
}

char *string_to_cstr(Arena *arena, String s) {
    char *cstr = (char *)arena_alloc(arena, s.length + 1);
    memcpy(cstr, s.str, s.length);
    cstr[s.length] = '\0';
    return cstr;
}

String string_format(Arena *arena, const char *format, ...) {
    va_list args;
    va_start(args, format);
    usize length = vsnprintf(NULL, 0, format, args);
    va_end(args);

    u8 *data = (u8 *)arena_alloc(arena, length + 1);
    va_start(args, format);
    vsnprintf((char *)data, length + 1, format, args);
    va_end(args);

    return (String){.str = data, .length = length};
}

String string_from_ctr(Arena *arena, char *cstr) {
    usize length = strlen(cstr);
    u8 *data = (u8 *)arena_alloc(arena, length);
    memcpy(data, cstr, length);
    return (String){.str = data, .length = length};
}

String string_copy(Arena *arena, String s) {
    u8 *data = (u8 *)arena_alloc(arena, s.length);
    memcpy(data, s.str, s.length);
    return (String){.str = data, .length = s.length};
}

String string_concat(Arena *arena, String a, String b) {
    u64 length = a.length + b.length;
    u8 *str = (u8 *)arena_alloc(arena, sizeof(u8) * length);
    memcpy(str, a.str, a.length);
    memcpy(&str[a.length], b.str, b.length);
    return (String){.str = str, .length = length};
}

u8 string_at(String s, usize index) {
#ifdef STRING_NO_BOUNDS_CHECK
    if (index >= s.length) {
        log_error("Index out of bounds: %zu >= %llu\n", index, s.length);
        exit(EXIT_FAILURE);
    }
#endif
    return s.str[index];
}


void string_dump_to_file(String s, FILE *file) {
    fwrite(s.str, sizeof(char), s.length, file);
}
