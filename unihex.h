#ifndef UNIHEX_H
#define UNIHEX_H

#include <stdio.h>
#include <string.h>

int utf8_char_len(unsigned char c);
int utf8_to_unicode(const unsigned char *ch);

#endif
