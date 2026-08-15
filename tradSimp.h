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

char *han2pin(const char *input_utf8);
bool is_traditional(const char *str);
void st_convert(const char *original, char **simplified, char **traditional);

#endif
