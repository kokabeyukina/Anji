#include "entrans.h"

char* zh2enshtrans(char *zh_sentence){
    if(!zh_sentence) return NULL;

    size_t cmd_len = strlen(zh_sentence) + 32;
    char *command = malloc(cmd_len);
    if(!command) return NULL;

    snprintf(command, cmd_len, "trans -b zh:en \"%s\"", zh_sentence); // -b means brief output (just the translation)

    FILE *fp = popen(command, "r");
    free(command);
    if(fp == NULL){
        perror("Failed to run command");
        return NULL;
    }

    size_t bsize = 256;
    size_t total_len = 0;
    char *buffer = malloc(bsize);
    if(!buffer){
        pclose(fp);
        return NULL;
    }
    buffer[0] = '\0';

    char chunk[256];
    while(fgets(chunk, sizeof(chunk), fp) != NULL){
        size_t chunk_len = strlen(chunk);
        
        // Resize buffer if the new content exceeds current capacity
        if(total_len + chunk_len >= bsize){
            bsize *= 2; // Double the buffer size
            char *new_buffer = realloc(buffer, bsize);
            if(!new_buffer){
                perror("Allocation failed");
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
    return buffer; // Remember to use free() on the caller function
}
