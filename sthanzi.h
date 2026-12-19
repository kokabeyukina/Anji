#ifndef STHANZI_H
#define STHANZI_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <opencc/opencc.h>
#include <unicode/utrans.h>
#include <unicode/ustring.h>
// #include <unicode/utypes.h>

// Returns the pinyin of a sentence in Chinese.
char *han2pin(const char *input_utf8);

// Checks if a character is traditional (True) or simplified (False).
bool is_traditional(const char *str);

// Converts a sentence to its opposite type (simplified or traditional) and writes each into its designated pointer.
// Warning: Sets traditional to NULL if simplified and traditional are the same!!
void st_convert(const char *original, char **simplified, char **traditional);

#endif
