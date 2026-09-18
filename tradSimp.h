#ifndef TRADSIMP_H
#define TRADSIMP_H

#include <opencc/opencc.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unicode/ustring.h>
#include <unicode/utrans.h>
#include <unicode/utypes.h>

// Returns the pinyin of a sentence in Chinese.
char *han2pin(const char *input_utf8);

// Checks if a character is traditional (True) or simplified (False).
bool is_traditional(const char *str);

// Converts a sentence to its opposite type (simplified or traditional) and writes each into its designated pointer.
// WARNING!! Sets traditional to NULL if simplified and traditional are the same!!
void st_convert(const char *original, char **simplified, char **traditional);

#endif
