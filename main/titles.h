// pianolog — optional names for takes (titles.c)
#pragma once
#include <stdbool.h>
#include <stddef.h>

#define TITLE_MAX 81                // 80 bytes of UTF-8 plus the terminator

void titles_init(void);
// Whole list, for looking up many takes at once. Free it; NULL when there are no names.
char *titles_load(void);
// Name of one take from a list returned by titles_load(); "" when it has none.
bool titles_find(const char *all, const char *day, const char *file, char *out, size_t cap);
// Sets the name of a take; an empty title removes it. False when the list could not be saved.
bool titles_set(const char *day, const char *file, const char *title);
// Removes control characters, trims spaces, and cuts to cap without splitting a UTF-8 character.
void titles_clean(const char *in, char *out, size_t cap);
void titles_json_escape(const char *in, char *out, size_t cap);
