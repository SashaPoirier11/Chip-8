#include <stdio.h>
#include <stdlib.h>
#include <chip8.h>
#include <platform.h>
#include <time.h>






int main(int argc, char *argv[]) {
    srand((unsigned int) time(NULL));
    int status = 1;
    MEMORY_Type memory = {0};
    init_memory(&memory);

    if(argc == 2) {
        int cycle=0;
        load_ROM(argv[1], &memory);
        while(status == 1) {
            status = fetch_decode(&memory);
            cycle+=1;
            if(DEBUG && cycle==30) {
                status=0;
            }
        }
        if(DEBUG) memory_debug(&memory);
    }






    return EXIT_SUCCESS;
}
