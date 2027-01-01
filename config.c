#include "config.h"
#include <stdlib.h>

void fprint_helpmsg(FILE *fs){
        fputs(
            "Usage: $anji [Sentence in Chinese 1] [Sentence in Chinese 2] ...\n"
            "Flags:\n"
            "  --in=[filepath]        Gets sentences from the specified file. Defaults to `in.txt`.\n"
            "  --out=[filepath]       Dumps output into the specified file. Defaults to `out.txt`.\n"
            "  -p                     Forces output to be printed if using `--out` flag.\n"
            "\n"
            "You can also use files as input stream using `< [input file]` or `cat [input file] |`, and also pipe the result to another file using `> [output file].`\n"
            "The sentences in input files must be divided by a new line character '\\n'.\n", 
            fs
        );
}

size_t count_lines(const char *text){
    if(!text || text[0] == '\0') 
        return 0;

    size_t count = 1;
    for(const unsigned char *cp = (const unsigned char *)text; *cp != '\0'; cp++){
        if(*cp == '\n') count++;
    }
    return count;
}

char **split_lines(char *buffer, char **lnptrs, size_t *lnc){
    if(!lnc){
        errno = EINVAL;
        return NULL;
    }

    if(!buffer || *buffer == '\0') return lnptrs;

    size_t buf_lnc = count_lines(buffer);
    size_t max_entries = *lnc + buf_lnc + 1;

    if(max_entries > SIZE_MAX / sizeof(char*)){
        errno = EOVERFLOW;
        return NULL;
    }

    char **resized = realloc(lnptrs, max_entries * sizeof(char*));
    if(!resized){
        if(!errno) errno = ENOMEM;
        return NULL;
    }
    lnptrs = resized;

    size_t count = *lnc;
    char *line = buffer;
    for(char *cptr = buffer; *cptr != '\0'; cptr++){
        if(*cptr == '\n'){
            *cptr = '\0';

            if(*(cptr+1) != '\n' && *(cptr+1) != '\0')
                line = cptr + 1;
        }else{
            if(*(cptr+1) == '\n' || *(cptr+1) == '\0')
                lnptrs[count++] = line;
        }
    }

    if(count > 0 && max_entries > count + 1){
        char **shrunk = realloc(lnptrs, (count + 1) * sizeof(char*));
        if(shrunk) lnptrs = shrunk;
    }

    *lnc = count;
    return lnptrs;
}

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

char *get_filestream(FILE *file){
    if(!file){
        errno = EINVAL;
        return NULL;
    }

    // Create a buffer for the file stream
    size_t capacity = 256; // Start with 0.25 KB
    size_t len = 0;
    char *buf = malloc(capacity);
    if(!buf){
        if(!errno) errno = ENOMEM;
        fprintf(stderr, "\033[31m[get_filestream] File stream memory allocation failed: %s\n\033[0m", strerror(errno));
        exit(1);
    }

    // Read the input stream and double the buffer if necessary
    errno = 0;
    int c;
    while((c = fgetc(file)) != EOF){
        if(len >= capacity - 1){
            if(capacity > SIZE_MAX / 2){
                errno = EOVERFLOW;
                fprintf(stderr, "\033[31m[get_filestream] File is too big: %s\n\033[0m", strerror(errno));
                free(buf);
                exit(1);
            }
            capacity *= 2; // Double the stream_buffer size
            char *temp = realloc(buf, capacity);
            if(!temp){
                if(!errno) errno = ENOMEM;
                fprintf(stderr, "\033[31m[get_filestream] File stream memory reallocation failed: %s\n\033[0m", strerror(errno));
                free(buf);
                exit(1);
            }
            buf = temp;
        }
        buf[len++] = (char)c;
    }

    if(!file){
        fprintf(stderr, "\033[31m[get_filestream] Failed while reading file stream: %s\n\033[0m", strerror(errno ? errno : EIO));
        free(buf);
        exit(1);
    }

    buf[len] = '\0';
    return buf;
}

Config make_config(const int argc, const char **argv){
    if(argc < 0){
        fprintf(stderr, "\033[31m[make_config] Negative value passed to `argc`\n\033[0m");
        exit(1);
    }
    Config cfg = { 0 };

    cfg.was_streamed = !isatty(STDIN_FILENO); // Checks if there was an input stream.
    if(cfg.was_streamed){
        cfg.stream_buffer = get_filestream(stdin);

        if(cfg.stream_buffer && cfg.stream_buffer[0] != '\0'){
            errno = 0;
            cfg.sentences = split_lines(cfg.stream_buffer, NULL, &cfg.sentc);
            if(!cfg.sentences){
                fprintf(stderr, "\033[31m[make_config] Failed to split buffer lines: %s\n\033[0m", strerror(errno ? errno : ENOMEM));
                exit(1);
            }
        }

        if(argc + cfg.sentc > SIZE_MAX){
            fprintf(stderr, "\033[31m[make_config] Argument count overflow: %s\n\033[0m", strerror(EOVERFLOW));
            exit(1);
        } 

        size_t capacity = argc + cfg.sentc;
        if(capacity > 0){
            if(capacity > SIZE_MAX / sizeof(char*)){
                fprintf(stderr, "\033[31m[make_config] Sentence array size overflow: %s\n\033[0m", strerror(EOVERFLOW));
                exit(1);
            }
            errno = 0;
            char **resized = realloc(cfg.sentences, capacity * sizeof(char *));
            if(!resized){
                if(!errno) errno = ENOMEM;
                fprintf(stderr, "\033[31m[make_config] Reallocation for sentence ptrs failed: %s\n\033[0m", strerror(errno));
                exit(1);
            }
            cfg.sentences = resized;
        }
    }else{
        if((long unsigned)argc > SIZE_MAX / sizeof(char*)){
            fprintf(stderr, "\033[31m[make_config] Sentence array size overflow: %s\n\033[0m", strerror(EOVERFLOW));
            exit(1);
        }
        errno = 0;
        cfg.sentences = malloc(argc * sizeof(char *));
        if(!cfg.sentences){
            if(!errno) errno = ENOMEM;
            fprintf(stderr, "\033[31m[make_config] Allocation for sentence ptrs failed: %s\n\033[0m", strerror(errno));
            exit(1);
        }
    }

    if(argc > 1 && argv)
        for(int i = 1; i < argc; i++){
            const char *arg = argv[i];
            if(!arg) continue;

            if(strcmp(arg, "--in") == 0){
                cfg.use_infile = true;
                free(cfg.infile_path);
                cfg.infile_path = strdup(DEFAULT_INFILE);
                if(!cfg.infile_path){
                    fprintf(stderr, "\033[31m[make_config] `strdup` failed for `infile_path`: %s\n\033[0m", strerror(errno ? errno : ENOMEM));
                    exit(1);
                }

            }else if(strncmp(arg, "--in=", 5) == 0){
                cfg.use_infile = true;
                free(cfg.infile_path);
                const char *filepath = arg+5;
                cfg.infile_path = strdup(filepath[0] != '\0' ? filepath : DEFAULT_INFILE);
                if(!cfg.infile_path){
                    fprintf(stderr, "\033[31m[make_config] `strdup` failed for `infile_path`: %s\n\033[0m", strerror(errno ? errno : ENOMEM));
                    exit(1);
                }

            }else if(strcmp(arg, "--out") == 0){
                cfg.use_outfile = true;
                free(cfg.outfile_path);
                cfg.outfile_path = strdup(DEFAULT_OUTFILE);
                if(!cfg.outfile_path){
                    fprintf(stderr, "\033[31m[make_config] `strdup` failed for `outfile_path`: %s\n\033[0m", strerror(errno ? errno : ENOMEM));
                    exit(1);
                }

            }else if(strncmp(arg, "--out=", 6) == 0){
                cfg.use_outfile = true;
                free(cfg.outfile_path);
                const char *filepath = arg+6;
                cfg.outfile_path = strdup(filepath[0] != '\0' ? filepath : DEFAULT_OUTFILE);
                if(!cfg.outfile_path){
                    fprintf(stderr, "\033[31m[make_config] `strdup` failed for `outfile_path`: %s\n\033[0m", strerror(errno ? errno : ENOMEM));
                    exit(1);
                }

            }else if(strcmp(arg, "-p") == 0){
                cfg.force_print = true;

            }else if(strcmp(arg, "-h") == 0){
                fprint_helpmsg(stdout);
                exit(0);

            }else{
                cfg.sentences[cfg.sentc++] = (char *)arg;
            }
        }

    if(cfg.use_infile){
        errno = 0;
        FILE *file = fopen_home(cfg.infile_path, "r");
        if(!file){
            fprintf(stderr, "\033[31m[make_config] Failed to open %s: %s\n\033[0m", cfg.infile_path, strerror(errno ? errno : EIO));
            exit(1);
        }

        cfg.infile_buffer = get_filestream(file);

        errno = 0;
        if(fclose(file) != 0){
            fprintf(stderr, "\033[31m[make_config] Failed to close %s: %s\n\033[0m", cfg.infile_path, strerror(errno ? errno : EIO));
            exit(1);
        }
        file = NULL;

        if(cfg.infile_buffer && cfg.infile_buffer[0] != '\0'){
            errno = 0;
            cfg.sentences = split_lines(cfg.infile_buffer, cfg.sentences, &cfg.sentc);
            if(!cfg.sentences){
                fprintf(stderr, "\033[31m[make_config] Failed to split buffer lines: %s\n\033[0m", strerror(errno ? errno : ENOMEM));
                exit(1);
            }
        }
    }

    if(cfg.sentc == 0){
        free(cfg.sentences);
        cfg.sentences = NULL;
    }

    return cfg;
}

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
    cfg->infile_buffer = NULL;
    cfg->sentc = 0;
}

void output_ankif(const Config *cfg){
    FILE *file = NULL;
    if(cfg->use_outfile){
        errno = 0;
        file = fopen_home(cfg->outfile_path, "w");
        if(!file){
            fprintf(stderr, "\033[31m[output_ankif] Failed to open %s: %s\n\033[0m", cfg->outfile_path, strerror(errno ? errno : EIO));
            exit(1);
        }
    }

    for(size_t i = 0; i < cfg->sentc; i++){
        char *fsentence = sprint_ankif(cfg->sentences[i]);
        const char *line = fsentence ? fsentence : "";

        if(cfg->use_outfile && file){
            errno = 0;
            if(fprintf(file, "%s", line) < 0){
                fprintf(stderr, "\033[31m[output_ankif] Failed to write line %d to %s: %s\n\033[0m", (int)i+1, cfg->outfile_path, strerror(errno ? errno : EIO));
                free(fsentence);
                fclose(file);
                exit(1);
            }
        }

        if(cfg->force_print || !cfg->use_outfile)
            printf("%s", line);

        free(fsentence);
    }

    if(file){
        errno = 0;
        if(fclose(file) != 0){
            fprintf(stderr, "\033[31m[output_ankif] Failed to close %s: %s\n\033[0m", cfg->outfile_path, strerror(errno ? errno : EIO));
            exit(1);
        }
        file = NULL;
    }
}
