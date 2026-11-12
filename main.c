#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hexdump.h"
#include "wstring/wstring.h"

int main(int argc, char *argv[]) {

    if(argc == 1) {
        printf("No arguments provided.");
        exit(-1);
    }

    FILE *f = NULL;
    unsigned char *buff = NULL;
    size_t size = 0;


    // first argument after file name is always the file name.
    f = fopen(argv[1], "rb");
    if(f == NULL) {
        printf("No such file or directory.\n");
        exit(-1);
    }

    fseek(f, 0, SEEK_END);
    size = ftell(f);
    buff = (unsigned char *)malloc(size + 1);
    rewind(f);

    if(buff == NULL) {
        printf("Failed to allocate memory inside buffer, exiting.\n");
        exit(-1);
    }

    size_t bytesRead = fread(buff, 1, size, f);
    buff[bytesRead] = '\0';
    fclose(f);

    // looping through the arguments
    for (int i = 2; i < argc; i++) {
        
    }
    
    hexdump(buff, size);
    free(buff);

    return 0;
}