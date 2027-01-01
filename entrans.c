#include "entrans.h"

char *zh2enshtrans(char *zh_sentence){
    if(!zh_sentence) return NULL;

    size_t cmd_len = strlen(zh_sentence) + 32;
    char *command = malloc(cmd_len);
    if(!command){
        fprintf(stderr, "\033[31m[zh2enshtrans] Command buffer memory allocation failed\n\033[0m");
        return NULL;
    }
    snprintf(command, cmd_len, "trans -b zh:en \"%s\"", zh_sentence); // -b means brief output (just the translation)

    FILE *fp = popen(command, "r");
    free(command);
    if(!fp){
        fprintf(stderr, "\033[31m[zh2enshtrans] Failed to run command\n\033[0m");
        return NULL;
    }

    size_t buf_size = 256;
    size_t total_len = 0;
    char *buffer = malloc(buf_size);
    if(!buffer){
        fprintf(stderr, "\033[31m[zh2enshtrans] Command return buffer memory allocation failed\n\033[0m");
        pclose(fp);
        return NULL;
    }
    buffer[0] = '\0';

    char chunk[256];
    while(fgets(chunk, sizeof(chunk), fp) != NULL){
        size_t chunk_len = strlen(chunk);
        
        // Resize buffer if the new content exceeds current capacity
        if(total_len + chunk_len >= buf_size){
            buf_size *= 2; // Double the buffer size
            char *new_buffer = realloc(buffer, buf_size);
            if(!new_buffer){
                fprintf(stderr, "\033[31m[zh2enshtrans] Command return buffer memory reallocation failed\n\033[0m");
                free(buffer);
                pclose(fp);
                return NULL;
            }
            buffer = new_buffer;
        }
        
        // Append chunk to the buffer
        strcpy(buffer + total_len, chunk);
        total_len += chunk_len;
    }

    pclose(fp);
    return buffer; // Caller must Free
}
