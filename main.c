#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "wfile/wfile.h"

#define PNG_H_SIZE 8
#define PNG_CHUNK_PART 4
#define PNG_CHUNK_FIXED_SIZE (PNG_CHUNK_PART * 3)
#define PNG_CRITICAL_CHUNKS_NUM 4

const unsigned char PNG_SIGNATURE[8] = {0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A};

typedef struct {
    uint8_t length[4];
    uint8_t type[4];
    uint8_t crc[4];
    uint8_t data[];
} chunk;

typedef struct {
    char header[8];
    size_t chunks_count;
    chunk **chunks;
} png_obj;

size_t binToInt(uint8_t byte[4], size_t size) {
    
    size_t len = 0;
    for(size_t i = 0; i < size; i++) len = len << 8 | byte[i];

    return len;
}

void print_chunks_list(png_obj *png) {

    char type[5];
    memset(type, 0, 5);

    for(int i = 0; i < png->chunks_count; i++) {
        chunk *c = png->chunks[i];

        memcpy(type, c->type, PNG_CHUNK_PART);
        printf("----\t%s Chunk Found (%d bytes)\t----\n", type, binToInt(c->length, PNG_CHUNK_PART));
    }
}

/* the signature is always at the start and takes 8 bites,
so we read the beginning of the buffer
*/
int is_png(char *buffer) {
    return memcmp(buffer, PNG_SIGNATURE, 8);
}

png_obj* create_png_obj(char *filename) {

    wbuffer *file = wread_file(filename);
    uint8_t *f_buffer = file->buffer;
    
    png_obj *new_png = NULL;
    size_t bytes_processed = 0;
    new_png = malloc(sizeof(png_obj));

    if(new_png == NULL) {
        printf("Failed to allocate memory for png_obj.\n");
        exit(-1);
    }
    memcpy(new_png->header, f_buffer, PNG_H_SIZE);
    f_buffer += PNG_H_SIZE;
    bytes_processed += PNG_H_SIZE;
    /*
    The critical chunks are 4, so the memory allocated should start
    from 4 * the size of the pointer of chunk.
    */
    new_png->chunks_count = 0;
    new_png->chunks = malloc(PNG_CRITICAL_CHUNKS_NUM * sizeof(chunk *));

    if(new_png->chunks == NULL) {
        printf("Failed to allocate memory for new_png->chunks.");
        exit(-1);
    }

    while(bytes_processed <= file->size) {
        uint32_t chunk_size = 0;
        for(int i = 0; i < PNG_CHUNK_PART; i++) {
            chunk_size = chunk_size << 8 | f_buffer[i];
        }

        chunk *c = malloc(sizeof(chunk) + chunk_size);

        if(c == NULL) {
            printf("Failed to allocate memory for chunk.");
            exit(-1);
        }

        if(new_png->chunks_count >= PNG_CRITICAL_CHUNKS_NUM) {
            new_png->chunks = realloc(new_png->chunks, sizeof(chunk *) * (new_png->chunks_count * 2));
        }
        /* creating chunks
        4 bytes length | 4 bytes type | variable bytes for data | 4 bytes for crc
        */
        memcpy(c->length, f_buffer, PNG_CHUNK_PART);
        f_buffer += PNG_CHUNK_PART;

        memcpy(c->type, f_buffer, PNG_CHUNK_PART);
        f_buffer += PNG_CHUNK_PART;

        memcpy(c->data, f_buffer, chunk_size);
        f_buffer += chunk_size;

        memcpy(c->crc, f_buffer, PNG_CHUNK_PART);
        f_buffer += PNG_CHUNK_PART;

        bytes_processed += PNG_CHUNK_FIXED_SIZE + chunk_size;
        new_png->chunks[new_png->chunks_count] = c;
        new_png->chunks_count++;

        if (memcmp(c->type, "IEND", 4) == 0) {
            break;
        }
    }

    // printf("%d %d\n", bytes_processed, file->size);

    free(file);
    return new_png;
}


int main(int argc, char *argv[]) {

    png_obj *png = create_png_obj("portrait.png");
    // print_chunks_list(png);

    
    return 0;
}