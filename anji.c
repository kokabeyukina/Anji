// #include "rubyFormat.h"
#include "tradSimp.h"
#include "unihex.h"

int main(int argc, char *argv[]){
    const char *input = argc > 1 ? argv[1] : "这是测试句子";
    char *simp = "";
    char *trad = "";

    st_convert(input, &simp, &trad);
    char *pinyin = han2pin(input);
    printf("Simplified: %s\nTraditional: %s\nPinyin: %s\n", simp, trad, pinyin);

    char *c = "对";
    printf("binary of %s is ", c);
    for (size_t i = 0; i < strlen(c); i++)
        printf("%02X", (unsigned char)c[i]);
    printf("\nand UNICODE is %X\n", utf8_to_unicode((unsigned char *)c));

    return 0;
}
