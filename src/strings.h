#ifndef STRING_H
#define STRING_H

#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <assert.h>
#include <stdarg.h>
#include "base.h"
#include "arena.h"

typedef struct {
    const u8 *str;
    u64 length;
} String;

typedef struct StringBuilderNode {
    struct StringBuilderNode *next;
    String str;
} StringListNode;

typedef struct {
    StringListNode *head;
    StringListNode *tail;
} StringList;

#define string_lit(str) ((String){(u8 *)(str), sizeof((str)) - 1})
#define string_fmt(string) (int)(string).length, (string).str

void string_list_append(Arena *arena, StringList *sl, String s);
void string_list_prepend(Arena *arena, StringList *sl, String s);
String string_list_join(Arena *arena, StringList sl);

char *string_to_cstr(Arena *arena, String s);
String string_format(Arena *arena, const char *format, ...);
String string_from_ctr(Arena *arena, char *cstr);
String string_copy(Arena *arena, String s);
String string_concat(Arena *arena, String a, String b);
String string_substring(String s, isize start, isize end);
u8 string_at(String s, usize index);
void string_dump_to_file(String s, FILE *file);

#endif  // STRING_H
