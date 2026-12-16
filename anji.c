#include "config.h"

int main(int argc, char *argv[]){
    Config config = make_config(argc, argv);

    if(!config.was_streamed && argc <= 1){
        printf("Usage: %s [Sentence in Chinese 1] [Sentence in Chinese 2] ...\n", argv[0]);
        puts("Flags:\n"
             "  --in=[filepath]        Gets sentences from the specified file. Defaults to `in.txt`.\n"
             "  --out=[filepath]       Dumps output into the specified file. Defaults to `out.txt`.\n"
             "  -p                     Forces output to be printed if using `--out` flag.\n\n");

        puts("You can also use files as input stream using `< [input file]` or `cat [input file] |` and pipe the result to another file using `> [output file].`");
        puts("The sentences in input files must be divided by a new line character '\\n'.");
        return 0;
    }

    output_ankif(&config);

    free_config(&config);
    return 0;
}
