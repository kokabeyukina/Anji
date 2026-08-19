#ifndef UNIHEX_H
#define UNIHEX_H

#include <stdio.h>
#include <string.h>

/**********************************************************
 * The use of these functions have been deprecated since  *
 * the adoption of wchars for character manipulation.     *
 * But I choose to keep them because I find them cute. =) *
 **********************************************************/

// Checks how many bytes a character has.
int utf8_char_len(unsigned char c);

// Returns the UNICODE for a character encoded in utf-8.
int utf8_to_unicode(const unsigned char *ch);

#endif
