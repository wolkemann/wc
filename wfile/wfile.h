#ifndef W_FILE_H
#define W_FILE_H

#include <stdint.h>

typedef struct wbuffer {
    size_t size;
    uint8_t buffer[];

} wbuffer;
/**
 * @brief Reads a file and stores its data together with the bytes size.
 * Automatically allocates the necessary memory with the usual checks
 * and returns a pointer to where the structure is saved. 
 * 
 * @param filename  `char *` name of the file to read.
 * @returns      `*wbuffer`.
 */
wbuffer *wread_file(const char *filename);

#endif