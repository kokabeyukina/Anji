#include "rubyFormat.h"
#include "tradSimp.h"
#include <unistd.h>
//#include "unihex.h"

// Gets the hole input stream
char *get_inputstream(){
    // Create a buffer for the input stream
    size_t stream_buffer_size = 256; // Start with 0.25 KB
    size_t total_read = 0;
    char *stream_buffer = malloc(stream_buffer_size);
    if(!stream_buffer){
        perror("Allocation failed");
        exit(1);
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
                exit(1);
            }
            stream_buffer = temp;
        }
        stream_buffer[total_read++] = (char)c;
    }
    stream_buffer[total_read] = '\0';

    return stream_buffer;
}

int main(int argc, char *argv[]){
    char *simp;
    char *trad;
    if(!isatty(STDIN_FILENO)){ // Checks if there was an input stream. If not try to get a string from argv
        char *stream_buffer = get_inputstream();
        st_convert(stream_buffer, &simp, &trad);
        free(stream_buffer);
    }else{
        st_convert(argc > 1 ? argv[1] : "这是测试句子", &simp, &trad);
    }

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
