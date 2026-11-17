#include <stdio.h>
#include <stdlib.h>
#include "wfile.h"

wbuffer* wread_file(char *filename) {
    FILE *f;
    size_t f_size = 0;
    wbuffer *buffer = NULL;

    f = fopen(filename, "r");

    if(f == NULL) {
        printf("Error: could not open %s.\n", filename);
        exit(-1);
    }

    fseek(f, 0, SEEK_END);
    f_size = ftell(f);
    rewind(f);

    buffer = malloc(sizeof(wbuffer) + f_size);

    if(buffer == NULL) {
        printf("Error: could not allocate memory for buffer.\n");
        exit(-1);
    }
    buffer->size = f_size;

    fread(buffer->buffer, f_size, 1, f);
    fclose(f);
    
    printf("%d\n", buffer->size);
    
    return buffer;
}