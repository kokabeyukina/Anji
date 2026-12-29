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

// Converts the sentence into simplified and traditional.
// If the original sentence contains both traditional and simplified characters, 
// the string set to `simplified` will be simply a copy of `original`.
// Warning: Sets traditional to NULL if simplified and traditional versions are the same!!
// Returns 0 if nothing goes wrong.
int st_convert(const char *original, char **simplified, char **traditional);

#endif
