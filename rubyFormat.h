#ifndef RUBYFORMAT_H
#define RUBYFORMAT_H

#include <locale.h>
#include <wchar.h>
#include <wctype.h>
#include "tradSimp.h"
#include "entrans.h"

// Checks if the characters is in the CJK range.
int is_hanzi(wchar_t c);

// Checks if the character is a latin/chinese punctuation.
int is_punctuation(wchar_t c);

// Returns the tone of the character.
int wcpytone(wchar_t c);

// Returns the tone of a pinyin syllable.
int get_pywstr_tone(const wchar_t *syllable);

// Returns a ruby tag formatted string with tone classes. e.g.: <ruby class=tone4>例<rt>lì</rt></ruby>
// The returned value must be freed.
char *sprint_rubyf(const char *sentence, const char *pinyin);

// Returns a string formatted for Anki importing.
// The returned value must be freed.
char *sprint_ankif(char *sentence);

#endif
