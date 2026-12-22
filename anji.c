#include "config.h"

int main(int argc, char *argv[]){
    Config config = make_config(argc, (const char **)argv);

    if(!config.was_streamed && argc <= 1){
        fprint_helpmsg(stderr);
        return 2;
    }

    output_ankif(&config);

    free_config(&config);
    return 0;
}
