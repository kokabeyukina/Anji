#ifndef RUBYFORMAT_H
#define RUBYFORMAT_H

#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

// Returns a ruby tag formatted string with tone classes. e.g.: <ruby class=tone4>例<rt>lì</rt></ruby>
char *generate_ruby_string(const char *sentence, const char *pinyin);

#endif
