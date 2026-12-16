#include "rubyFormat.h"
#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

// Count number of lines. Returns number of '\\n' + 1 or 0 if empty.
size_t count_lines(const char *text){
    if(!text || strlen(text) == 0) return 0;

    size_t count = 1;
    for(const unsigned char *cp = (const unsigned char *)text; *cp != '\0'; cp++){
        if(*cp == '\n') ++count;
    }
    return count;
}

// Replaces '\\n' by '\\0' in the input buffer and returns an array of pointers to each string.
// The returned value must be freed.
char **split_lines(char *buffer, char **lnptrs, size_t *lnc){
    if(!buffer || *buffer == '\0') return NULL;

    size_t initlnc = *lnc;
    size_t buf_lnc = count_lines(buffer);

    lnptrs = realloc(lnptrs, (initlnc + buf_lnc + 1) * sizeof(char*));
    if(!lnptrs) return NULL;

    char *line = buffer;
    for(char *cptr = buffer; *cptr != '\0'; cptr++){
        if(*cptr == '\n'){
            *cptr = '\0';

            if(*(cptr+1) != '\n' && *(cptr+1) != '\0')
                line = cptr + 1;
        }else{
            if(*(cptr+1) == '\n' || *(cptr+1) == '\0')
                lnptrs[(*lnc)++] = line;
        }
    }

    if(*lnc > 0 && buf_lnc + initlnc > *lnc + 1){
        char **shrunk = realloc(lnptrs, (*lnc + 1) * sizeof(char*));
        if(shrunk) lnptrs = shrunk;
    }

    return lnptrs;
}

// fopen that expands `~`.
// Does not cover edge cases and `~User`.
FILE *fopen_home(const char *path, const char *mode){
    if(path[0] == '~' && (path[1] == '\0' || path[1] == '/')){
        const char *home = getenv("HOME");
        if(!home) return NULL;

        size_t len = strlen(home) + strlen(path); // Covers '\0' since we drop '~'
        char *buf = malloc(len);
        if(!buf) return NULL;

        snprintf(buf, len, "%s%s", home, path + 1);
        FILE *fp = fopen(buf, mode);
        free(buf);
        return fp;
    }
    return fopen(path, mode);
}

// Gets the whole file stream. Use `stdin` as file for piped input.
// The returned value must be freed.
char *get_filestream(FILE *file){
    if(!file) return NULL;

    // Create a buffer for the file stream
    size_t capacity = 256; // Start with 0.25 KB
    size_t len = 0;
    char *buf = malloc(capacity);
    if(!buf){
        perror("Allocation failed");
        exit(1);
    }

    // Read the input stream and double the buffer if necessary
    int c;
    while((c = fgetc(file)) != EOF){
        if(len >= capacity - 1){
            if(capacity > SIZE_MAX / 2){
                perror("File is too big.");
                free(buf);
                exit(1);
            }
            capacity *= 2; // Double the stream_buffer size
            char *temp = realloc(buf, capacity);
            if(!temp){
                perror("Reallocation failed");
                free(buf);
                exit(1);
            }
            buf = temp;
        }
        buf[len++] = (char)c;
    }

    buf[len] = '\0';
    return buf;
}

// Returns the copied buffer of `src`.
// The returned value must be freed.
static char *dup_str(const char *src){
    size_t len = strlen(src) + 1;
    char *copy = malloc(len);
    if(copy) memcpy(copy, src, len);
    return copy;
}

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
Config make_config(int argc, char **argv){
    Config cfg = { 0 };

    cfg.was_streamed = !isatty(STDIN_FILENO); // Checks if there was an input stream. If not, try to get a string from argv
    if(cfg.was_streamed){
        cfg.stream_buffer = get_filestream(stdin);
        cfg.sentences = split_lines(cfg.stream_buffer, NULL, &cfg.sentc);

        size_t capacity = (size_t)(argc - 1) + cfg.sentc;
        char **resized = realloc(cfg.sentences, capacity * sizeof(char *));
        if(!resized){
            free(resized);
            return cfg;
        }
        cfg.sentences = resized;
    }else{
        size_t capacity = (size_t)(argc - 1);
        cfg.sentences = malloc(capacity * sizeof(char *));
    }

    if(argc > 1 && argv)
        for(int i = 1; i < argc; i++){
            const char *arg = argv[i];
            if(!arg) continue;

            if(strcmp(arg, "--in") == 0){
                cfg.use_infile = true;
                free(cfg.infile_path);
                cfg.infile_path = dup_str("in.txt");
            }else if(strncmp(arg, "--in=", 5) == 0){
                cfg.use_infile = true;
                free(cfg.infile_path);
                cfg.infile_path = dup_str(arg + 5);
            }else if(strcmp(arg, "--out") == 0){
                cfg.use_outfile = true;
                free(cfg.outfile_path);
                cfg.outfile_path = dup_str("out.txt");
            }else if(strncmp(arg, "--out=", 6) == 0){
                cfg.use_outfile = true;
                free(cfg.outfile_path);
                cfg.outfile_path = dup_str(arg + 6);
            }else if(strcmp(arg, "-p") == 0){
                cfg.force_print = true;
            }else{
                cfg.sentences[cfg.sentc++] = (char *)arg;
            }
        }

    if(cfg.use_infile){
        FILE *infile = fopen_home(cfg.infile_path, "r");
        cfg.infile_buffer = get_filestream(infile);
        fclose(infile);

        cfg.sentences = split_lines(cfg.infile_buffer, cfg.sentences, &cfg.sentc);
    }

    if(cfg.sentc == 0){
        free(cfg.sentences);
        cfg.sentences = NULL;
    }

    return cfg;
}

// Frees the owned buffers of a `Config` instance.
void free_config(Config *cfg){
    if(!cfg) return;
    free(cfg->infile_path);
    free(cfg->outfile_path);
    free(cfg->sentences);
    free(cfg->stream_buffer);
    free(cfg->infile_buffer);
    cfg->infile_path = NULL;
    cfg->outfile_path = NULL;
    cfg->sentences = NULL;
    cfg->stream_buffer = NULL;
    cfg->sentc = 0;
}

// Outputs the results based on Config flags and sentences.
void output_ankif(const Config *cfg){
    FILE *file = NULL;
    if(cfg->use_outfile){
        if(!(file = fopen_home(cfg->outfile_path, "w"))){
            fprintf(stderr, "Failed to open %s\n", cfg->outfile_path);
            return;
        }
    }

    for(size_t i = 0; i < cfg->sentc; i++){
        char *fsentence = sprint_ankif(cfg->sentences[i]);

        if(cfg->use_outfile && file)
            if(fprintf(file, "%s", fsentence ? fsentence : "") < 0){
                fprintf(stderr, "Failed to write line %d to %s", (int)i+1, cfg->outfile_path);
                fclose(file);
                return;
            }

        if(cfg->force_print || !cfg->use_outfile)
            printf("%s", fsentence);

        free(fsentence);
    }

    if(file){
        if(fclose(file) != 0)
            fprintf(stderr, "Failed to close %s\n", cfg->outfile_path);
        file = NULL;
    }
}

int main(int argc, char *argv[]){
    Config config = make_config(argc, argv);

    if(!config.was_streamed && argc <= 1){
        printf("Usage: %s [Sentence in Chinese 1] [Sentence in Chinese 2] ...\n", argv[0]);
        puts("You can also use files as input stream using < [input file] and pipe the result to another file using > [output file].");
        puts("The sentences in the input file must be divided by a new line character '\\n'.");
        return 0;
    }

    output_ankif(&config);

    free_config(&config);
    return 0;
}
