#ifndef RUBYFORMAT_H
#define RUBYFORMAT_H

#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

// Checks if the characters is in the CJK range.
int ishanzi(wchar_t c);

// Checks if the character is a latin/chinese punctuation.
int ispunctuation(wchar_t c);

// Returns the tone of the character.
int wcpytone(wchar_t c);

// Returns the tone of a pinyin dyllable.
int get_pywstr_tone(const wchar_t *syllable);

// Returns a ruby tag formatted string with tone classes. e.g.: <ruby class=tone4>例<rt>lì</rt></ruby>
char *srubyf(const char *sentence, const char *pinyin);

#endif
