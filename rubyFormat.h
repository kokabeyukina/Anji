#ifndef RUBYFORMAT_H
#define RUBYFORMAT_H

#include "unihex.h"
#include <ctype.h>
#include <stdlib.h>

int is_general_punctuation(unsigned char c);
int is_fullwidth_punctuation(const char *s, int len);
void clean_pinyin_token(const char *src, char *dest, size_t dest_size);
char *create_ruby_text(const char *chinese, const char *pinyin);

#endif
