#ifndef STHANZI_H
#define STHANZI_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <errno.h>
#include <opencc/opencc.h>
#include <unicode/utrans.h>
#include <unicode/ustring.h>

// Returns the pinyin of a sentence in Chinese.
// The returned value must be freed.
char *get_pinyin(const char *input_utf8);

// Checks if a character is traditional (1) or simplified (0).
// If the function fails it returns -1.
int is_traditional(const char *str);

// Converts a sentence to its opposite type (simplified or traditional) and writes each into its designated pointer.
// Warning: Sets traditional to NULL if simplified and traditional are the same!!
// Returns 0 if nothing goes wrong.
int st_convert(const char *original, char **simplified, char **traditional);

#endif
