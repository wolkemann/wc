#include <stdint.h>
#ifndef W_FILE_H
#define W_FILE_H

typedef struct {
    size_t size;
    uint8_t buffer[];

} wbuffer;

wbuffer* wread_file(char *filename);

#endif