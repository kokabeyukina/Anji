#ifndef CONFIG_H
#define CONFIG_H

#include "ankif.h"
#include <stddef.h>
#include <stdint.h>
#include <unistd.h>
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#define DEFAULT_INFILE "in.txt"
#define DEFAULT_OUTFILE "out.txt"

// Prints the default help message to the desired file stream.
void fprint_helpmsg(FILE *fs);

// Counts the number of lines. Returns the number of '\\n' + 1 or 0 if empty.
size_t count_lines(const char *text);

// Returns an array of pointers to each string.
// Replaces '\\n' by '\\0' in the buffer.
// The returned value must be freed.
char **split_lines(char *buffer, char **lnptrs, size_t *lnc);

// fopen that expands `~`.
// Does not cover edge cases and `~User`.
FILE *fopen_home(const char *path, const char *mode);

// Gets the whole file stream. Use `stdin` as file for piped input.
// The returned value must be freed.
char *get_filestream(FILE *file);



// Struct that manages flags, input streams and sentences.
typedef struct{
    bool use_infile;
    bool use_outfile;
    char *infile_path;
    char *outfile_path;
    char *infile_buffer;

    char **sentences;
    size_t sentc;

    bool was_streamed;
    char *stream_buffer;

    bool force_print;
} Config;

// Returns a `Config` instance based on the CLI arguments.
// The returned Config must be freed with `free_config`.
Config make_config(const int argc, const char **argv);

// Frees the owned buffers of a `Config` instance.
void free_config(Config *cfg);

// Outputs the results based on Config flags and sentences.
void output_ankif(const Config *cfg);

#endif
