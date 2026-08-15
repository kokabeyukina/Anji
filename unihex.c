#include "unihex.h"

int utf8_char_len(unsigned char c) {
    if(c < 0x80) return 1;
    if((c & 0xE0) == 0xC0) return 2;
    if((c & 0xF0) == 0xE0) return 3;
    if((c & 0xF8) == 0xF0) return 4;
    return 0;
}

int utf8_to_unicode(const unsigned char *c){
    if(!c) return -1;

    int charlen = utf8_char_len(c[0]);
    if(charlen == 0) return -1;
    if(charlen == 1) return c[0];

    static const unsigned char lead_mask[3] = {0b00011111, 0b00001111, 0b00000111};
    int result = c[0] & lead_mask[charlen - 2];

    for(int i = 1; i < charlen; i++){
        if((c[i] & 0b11000000) != 0b10000000) return -1;
        result = (result << 6) + (c[i] & 0b00111111);
    }
    return result;
}

/*int main(int argc, char *argv[]){
    char *c = argc > 1 ? argv[1] : "这";
    printf("binary of %s is ", c);
    for (size_t i = 0; i < strlen(c); i++) {
        printf("%02X", (unsigned char)c[i]);
    }
    printf("\nand UNICODE is %X\n", hex2uni(c));
    return 0;
}*/

/*
    1B
    0XXX XXXX

    2B
    110X XXXX 10XX XXXX

    3B
    1110 XXXX 10XX XXXX 10XX XXXX

    4B
    1111 0XXX 10XX XXXX 10XX XXXX 10XX XXXX

    Follow Byte
    ... 10XX XXXX ...
*/
