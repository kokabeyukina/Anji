#ifndef ENTRANS_H
#define ENTRANS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Returns the translation of the chinese sentence.
// Warning: Ensure that translate-shell is installed!!
// The returned value must be freed.
char* zh2enshtrans(char *zh_sentence);

#endif
