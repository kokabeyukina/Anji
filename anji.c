#include "rubyFormat.h"
#include "tradSimp.h"
//#include "unihex.h"

int main(int argc, char *argv[]){
    // Create a buffer for the input stream
    size_t stream_buffer_size = 256; // Start with 0.25 KB
    size_t total_read = 0;
    char *stream_buffer = malloc(stream_buffer_size);
    if(!stream_buffer){
        perror("Allocation failed");
        return 1;
    }

    // Read the input stream and double the buffer if necessary
    int c;
    while((c = getchar()) != EOF){
        if(total_read >= stream_buffer_size - 1){
            stream_buffer_size *= 2; // Double the stream_buffer size
            char *temp = realloc(stream_buffer, stream_buffer_size);
            if(!temp){
                perror("Reallocation failed");
                free(stream_buffer);
                return 1;
            }
            stream_buffer = temp;
        }
        stream_buffer[total_read++] = (char)c;
    }
    stream_buffer[total_read] = '\0';

    char *simp = "";
    char *trad = "";
    if(total_read > 0){ // Checks if there was an input stream. If not try to get a string from argv
        st_convert(stream_buffer, &simp, &trad);
    }else{
        st_convert(argc > 1 ? argv[1] : "这是测试句子", &simp, &trad);
    }
    free(stream_buffer);

    char *pinyin = han2pin(simp);
    char *simpRuby = generate_ruby_string(simp, pinyin);
    //printf("Simplified:  %s\nTraditional: %s\nPinyin: %s\nFormatted Simplified: %s\n", simp, trad, pinyin, simpRuby);
    printf("%s\n", simpRuby);

    /*
    char *c = "福";
    printf("binary of %s is ", c);
    for (size_t i = 0; i < strlen(c); i++)
        printf("%02X", (unsigned char)c[i]);
    printf("and UNICODE is %X\n", utf8_to_unicode((unsigned char *)c));
    */
    return 0;
}
