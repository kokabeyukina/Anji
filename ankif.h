#ifndef ANKIF_H
#define ANKIF_H

#include "sthanzi.h"
#include "entrans.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <locale.h>
#include <wchar.h>
#include <wctype.h>
#include <errno.h>

// Checks if the characters is in the CJK range.
bool is_whanzi(const wchar_t c);

// Checks if the character is a character found in pynyin syllables.
bool is_validpywc(const wchar_t c);

// Returns the tone of the character.
int get_pytone_wc(const wchar_t c);

// Returns the tone of a pinyin syllable.
// Defaults to zero in case of NULL ptrs or empty strings.
int get_pytone_wstr(const wchar_t *syllable);

// Returns a ruby tag formatted string with tone classes. e.g.: <ruby class=tone4>例<rt>lì</rt></ruby>
// The returned value must be freed.
char *sprint_rubyf(const char *sentence, const char *pinyin);

// Returns a string formatted for Anki importing.
// The returned value must be freed.
char *sprint_ankif(const char *sentence);

#endif
