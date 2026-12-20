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

// Checks if the characters is in the CJK range.
bool is_whanzi(wchar_t c);

// Checks if the character is a character found in pynyin syllables.
bool maybe_pywc(wchar_t c);

// Returns the tone of the character.
int get_pytone_wc(wchar_t c);

// Returns the tone of a pinyin syllable.
int get_pytone_wstr(const wchar_t *syllable);

// Returns a ruby tag formatted string with tone classes. e.g.: <ruby class=tone4>例<rt>lì</rt></ruby>
// The returned value must be freed.
char *sprint_rubyf(const char *sentence, const char *pinyin);

// Returns a string formatted for Anki importing.
// The returned value must be freed.
char *sprint_ankif(char *sentence);

#endif
