#include "rubyFormat.h"
#include "tradSimp.h"
#include "entrans.h"
#include <unistd.h>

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

// Prints the sentence in an anki importing format 
void printankif(char *sentence){
    char *simp;
    char *trad;

    st_convert(sentence, &simp, &trad);

    char *pinyin = han2pin(simp);
    char *simpRuby = srubyf(simp, pinyin);
    char *tradRuby = srubyf(trad, pinyin);
    free(pinyin);

    char *entrans = zh2enshtrans(simp);

    printf("%s|%s|%s\n", simpRuby, tradRuby ? tradRuby : "", entrans ? entrans : "Error: Translation failed");

    free(entrans);
}

int main(int argc, char *argv[]){
    if(!isatty(STDIN_FILENO)){ // Checks if there was an input stream. If not, try to get a string from argv
        char *stream_buffer = get_inputstream();

        char *line = stream_buffer;
        for(char *cptr = stream_buffer; *cptr != '\0'; cptr++){
            if(*cptr == '\n'){
                *cptr = '\0'; // Temporarily terminate the current line
                printankif(line);
                line = cptr + 1; // Advance to the next line start
            }
        }
        
        // Handle the last line if the file doesn't end with a newline
        if(*line != '\0'){
            printankif(line);
        }

        free(stream_buffer);
    }else{
        if(argc > 1){
            for(int i = 1; i < argc; i++){
                printankif(argv[i]);
            }
        }else{
            printf("Usage: %s [Sentence in Chinese 1] [Sentence in Chinese 2] ...\n", argv[0]);
            puts("You can also use files as input stream using < [file] and pipe the result to another file using > [file out].");
            puts("The sentences in the input file must be divided by a new line character '\\n'.");
        }
    }
    return 0;
}
