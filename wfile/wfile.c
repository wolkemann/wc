#include <stdio.h>
#include <stdlib.h>

size_t* wread_file(char *filename) {
    FILE *f;
    size_t f_size = 0;
    size_t *buffer = NULL;

    f = fopen(filename, "r");

    if(f == NULL) {
        printf("Error: could not open %s.\n", filename);
        exit(-1);
    }

    fseek(f, 0, SEEK_END);
    f_size = ftell(f);
    rewind(f);

    buffer = malloc(sizeof(size_t) * f_size + 1);

    if(buffer == NULL) {
        printf("Error: could not allocate memory for buffer.\n");
        exit(-1);
    }
    fread(buffer, f_size, 1, f);
    fclose(f);

    return buffer;
}