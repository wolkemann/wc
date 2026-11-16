#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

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

void print_png(png_obj *png) {

    char type[5];

    for(int i = 0; i < png->chunks_count; i++) {

        chunk *c = png->chunks[i];
        uint8_t *data = png->chunks[i]->data;

        memset(type, 0, 5);
        memcpy(type, c->type, PNG_CHUNK_PART);

        printf("--- %s Chunk Found (%d bytes)---\n", type, binToInt(c->length, PNG_CHUNK_PART));
        if(memcmp(type, "IHDR", PNG_CHUNK_PART) == 0) {
            /*printf("|width: %d", binToInt(data, PNG_CHUNK_PART));
            data += PNG_CHUNK_PART;
            printf("|height: %d", binToInt(data, PNG_CHUNK_PART));
            data += PNG_CHUNK_PART;
            printf("|Bit depth: %d", binToInt(data, 1));
            data += 1;
            printf("|Color type: %d", binToInt(data, 1));
            data += 1;
            printf("|Compression type: %d", binToInt(data, 1));
            data += 1;
            printf("|filter method: %d", binToInt(data, 1));
            data += 1;
            printf("|Interlace method: %d", binToInt(data, 1));*/
        } else if(memcmp(type, "pHYs", PNG_CHUNK_PART) == 0) {
            printf("|Pixels per unit, X axis: %d", binToInt(data, PNG_CHUNK_PART));
            data += PNG_CHUNK_PART;
            printf("|Pixels per unit, Y axis: %d", binToInt(data, PNG_CHUNK_PART));
            data += PNG_CHUNK_PART;
            printf("|Unit specifier: %d|", binToInt(data, 1));
        }

        printf("\n");
    }
}
/* the signature is always at the start and takes 8 bites,
so we read the beginning of the buffer
*/
int is_png(char *buffer) {
    return memcmp(buffer, PNG_SIGNATURE, 8);
}

png_obj* create_png_obj(uint8_t *buffer, size_t f_size) {

    png_obj *new_png = NULL;
    size_t bytes_processed = 0;
    new_png = malloc(sizeof(png_obj));

    if(new_png == NULL) {
        printf("Failed to allocate memory for png_obj.");
        exit(-1);
    }
    memcpy(new_png->header, buffer, PNG_H_SIZE);
    buffer += PNG_H_SIZE;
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

    while(bytes_processed <= f_size) {
        uint32_t chunk_size = 0;
        for(int i = 0; i < PNG_CHUNK_PART; i++) {
            chunk_size = chunk_size << 8 | buffer[i];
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
        memcpy(c->length, buffer, PNG_CHUNK_PART);
        buffer += PNG_CHUNK_PART;

        memcpy(c->type, buffer, PNG_CHUNK_PART);
        buffer += PNG_CHUNK_PART;

        memcpy(c->data, buffer, chunk_size);
        buffer += chunk_size;

        memcpy(c->crc, buffer, PNG_CHUNK_PART);
        buffer += PNG_CHUNK_PART;

        bytes_processed += PNG_CHUNK_FIXED_SIZE + chunk_size;
        new_png->chunks[new_png->chunks_count] = c;
        new_png->chunks_count++;

        if (memcmp(c->type, "IEND", 4) == 0) {
            break;
        }
    }
    return new_png;
}


int main(int argc, char *argv[]) {

    FILE *f;
    size_t f_size = 0;
    uint8_t *buffer = NULL;

    f = fopen("portrait.png", "rb");
    fseek(f, 0, SEEK_END);
    f_size = ftell(f);
    rewind(f);

    buffer = malloc(f_size * sizeof(uint8_t) + 1);

    if(buffer == NULL) {
        printf("Error: Could not allocate memory.\n");
        exit(-1);
    }
    fread(buffer, f_size, 1, f);
    fclose(f);

    if(is_png(buffer)) {
        printf("Error: not a png file.\n");
        exit(-1);
    }

    png_obj *png = create_png_obj(buffer, f_size);

    print_png(png);

    free(buffer);
    return 0;
}