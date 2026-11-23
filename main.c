#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "wfile/wfile.h"
#include <zlib.h>
#include <math.h>
#include <stdbool.h>

#define PNG_H_SIZE 8
#define PNG_CHUNK_PART 4
#define PNG_CHUNK_FIXED_SIZE (PNG_CHUNK_PART * 3)
#define PNG_CRITICAL_CHUNKS_NUM 4

const unsigned char PNG_SIGNATURE[8] = { 0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A };

typedef enum COLOR_TYPE { 
    GRAYSCALE, 
    TRUECOLOR = 2, 
    INDEXED = 3, 
    GRAY_ALPHA = 4, 
    TRUECOLOR_ALPHA = 6 
} COLOR_TYPE;

typedef struct IHDR {
    uint32_t width;
    uint32_t height;
    uint32_t bit_depth;
    COLOR_TYPE color_type;
    uint32_t compr_method;
    uint32_t filter_method;
    uint32_t inter_method; 
} IHDR;

typedef struct buffer_obj {
    size_t size;
    uint8_t stream[];
} buffer_obj;

typedef struct chunk {
    uint8_t length[4];
    uint8_t type[4];
    uint8_t data[];
} chunk;

typedef struct png_obj {
    uint8_t header[8];
    size_t chunks_count;
    chunk **chunks;
} png_obj;

typedef struct raw_png_obj {
    IHDR HDR;
    size_t size; 
    uint8_t data[];
} raw_png_obj;

/**
 * Stride in computer graphics is the length in bytes of a single
 * row of an image.
 */
uint32_t get_channels(COLOR_TYPE color_type) {
    uint32_t channels = 0;
    switch(color_type) {
        case GRAYSCALE:
        case INDEXED:
            channels = 1;
        break;
        case GRAY_ALPHA:
            channels = 2;
        break;
        case TRUECOLOR:
            channels = 3;
        break;
        case TRUECOLOR_ALPHA:
            channels = 4;
        break;
        default:
            printf("Invalid color type.");
            exit(-1);
        break;
    }

    return channels;
}

uint32_t get_scanline_stride(uint32_t width, COLOR_TYPE color_type, uint32_t bit_depth) {

    uint32_t channels = get_channels(color_type);
    uint32_t bits_per_row = 0; 

    bits_per_row = width * channels * bit_depth;
    return ((bits_per_row + 7) / 8) + 1;
}

size_t binToInt(uint8_t byte[], size_t size) {
    
    size_t len = 0;
    for(size_t i = 0; i < size; i++) len = len << 8 | byte[i];

    return len;
}

void print_png_map(uint8_t *uncompressed_buffer, uLongf uncompress_size, IHDR *header, uint32_t scanline_stride ) {

    // byte per pixel
    uint32_t bpp = get_channels(header->color_type);

    uint8_t *unfiltered_buffer = malloc(sizeof(uint8_t) * uncompress_size);
    if(unfiltered_buffer == NULL) {
        printf("Failed to allocated memory for uniltered_buffer");
        exit(-1);
    }

    unfiltered_buffer = memcpy(unfiltered_buffer, uncompressed_buffer, uncompress_size);

   for(uint32_t i = 0; i < header->height; i++) {

        uint32_t start_row = i * scanline_stride;
        uint8_t filter_type = unfiltered_buffer[start_row];

        printf("[%03d][Filter: %02X]\n", start_row, filter_type);

        for(uint32_t j = start_row + 1; j < start_row + scanline_stride; j++) {
            uint8_t left = 0;
            uint8_t current_pixel_channel = unfiltered_buffer[j];
            if(j > start_row + bpp) {
                left = unfiltered_buffer[j - bpp];
            }
            unfiltered_buffer[j] = current_pixel_channel + left;
            j % bpp != 0 ? printf("%d,", unfiltered_buffer[j]) : printf("%d ", unfiltered_buffer[j]);
            
        }
        break;
    }

    free(unfiltered_buffer);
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

void print_pixel(const raw_png_obj const *png, uint32_t x, uint32_t y) {

    IHDR hdr = png->HDR;
    uint8_t const *data = png->data;

    if(x > hdr.width || y > hdr.height) {
        printf("X or Y are greater than width (%d) or height (%d).\n", hdr.width, hdr.height);
        return;
    }

    size_t scanline_len =  get_scanline_stride(hdr.width, hdr.color_type, hdr.bit_depth);
    uint32_t bpp = get_channels(hdr.color_type);

    /**
     * 2x2 png
     * 
     *  [0 0000] [0000] [0 0000] [0000]
     * 
     */

    size_t pixel_start = y * scanline_len + 1 + (x * bpp);
    size_t pixel_end = pixel_start + bpp;

    printf("pixel start: %d\npixel end: %d\n", pixel_start, pixel_end);

    printf("Pixel at x=%d y=%d: ", x, y);
    for(size_t i = pixel_start; i < pixel_end; i++) {
        printf("%d ", data[i]);
    }

}

/* the signature is always at the start and takes 8 bites,
so we read the beginning of the buffer
*/
int is_png(char *buffer) {
    return memcmp(buffer, PNG_SIGNATURE, 8);
}

png_obj *read_png(const char *filename) {

    wbuffer *file = wread_file(filename);
    uint8_t *f_buffer = file->buffer;

    if(is_png(f_buffer) != 0) {
        printf("File is not a png file.");
        exit(-1);
    }
    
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

    while(bytes_processed + PNG_CHUNK_FIXED_SIZE <= file->size) {

        uint32_t chunk_size = binToInt(f_buffer, PNG_CHUNK_PART);
        chunk *c = malloc(sizeof(chunk) + chunk_size + PNG_CHUNK_PART);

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
        memcpy(c, f_buffer, PNG_CHUNK_FIXED_SIZE + chunk_size);

        f_buffer += PNG_CHUNK_FIXED_SIZE + chunk_size;
        bytes_processed += PNG_CHUNK_FIXED_SIZE + chunk_size;
        new_png->chunks[new_png->chunks_count] = c;
        new_png->chunks_count++;

        if (memcmp(c->type, "IEND", PNG_CHUNK_PART) == 0) {
            break;
        }
    }

    free(file);
    return new_png;
}

void free_png_obj(png_obj **png) {
    
    if(png == NULL || *png == NULL) return;
    
    size_t chunks_count = (*png)->chunks_count;
    for(size_t i = 0; i < chunks_count; i++) {
        free((*png)->chunks[i]);
    }

    free((*png)->chunks);
    free((*png));

    *png = NULL;
}


/**
 * get the IHDR chunk metadata in a more human readable way,
 * in case we need it.
 */
IHDR *create_IHDR_obj(png_obj *png) {

    chunk *IHDR_c = NULL;
    IHDR *IHDR_obj = NULL;

    for(size_t i; i < png->chunks_count; i++) {
        if(memcmp(png->chunks[i]->type, "IHDR", PNG_CHUNK_PART) != 0) continue;
        IHDR_c = png->chunks[i];
        break;
    }
    if(IHDR_c == NULL) {
        printf("IHDR not present in png_obj.");
        exit(-1);
    }

    IHDR_obj = malloc(sizeof(IHDR));
    if(IHDR_obj == NULL) {
        printf("Could not allocate memory for IHDR_obj.");
        exit(-1);
    }

    uint8_t *c_data = IHDR_c->data;

    IHDR_obj->width = binToInt(c_data, 4);
    c_data += PNG_CHUNK_PART;
    IHDR_obj->height = binToInt(c_data, 4);
    c_data += PNG_CHUNK_PART;
    IHDR_obj->bit_depth = binToInt(c_data, 1);
    c_data += 1;
    IHDR_obj->color_type = binToInt(c_data, 1);
    c_data += 1;
    IHDR_obj->compr_method = binToInt(c_data, 1);
    c_data += 1;
    IHDR_obj->filter_method = binToInt(c_data, 1);

    return IHDR_obj;
}

/**
 * Before decompressing IDAT, we need to concatenate every
 * chunk of such type to create one contiguous stream.
 */
buffer_obj *concat_IDAT(png_obj *png) {
    
    size_t chunks_count = png->chunks_count;
    chunk **chunks = png->chunks;
    size_t bytes_size = 0;
    buffer_obj *IDATs = NULL;
    uint8_t *offset_stream = NULL;

    for(size_t i = 0; i < chunks_count; i++) {
        if(memcmp(chunks[i]->type, "IDAT", PNG_CHUNK_PART) != 0) continue;
        bytes_size += binToInt(chunks[i]->length, PNG_CHUNK_PART);
    }

    IDATs = malloc(sizeof(buffer_obj) + bytes_size);
    if(IDATs == NULL) {
        printf("Could not allocate memory for IDAT_stream");
        exit(-1);
    }
    offset_stream = IDATs->stream;
    IDATs->size = bytes_size;

    for(size_t i = 0; i < chunks_count; i++) {
        if(memcmp(chunks[i]->type, "IDAT", PNG_CHUNK_PART) != 0) continue;
        chunk *c = chunks[i];
        uint8_t *c_data = chunks[i]->data;
        size_t c_length = binToInt(c->length, PNG_CHUNK_PART);
        
        memcpy(offset_stream, c_data, c_length);
        offset_stream += c_length;
    }

    return IDATs;
}

uint8_t paeth_predictor(uint8_t left, uint8_t up, uint8_t upper_left) {

    int32_t p = left + up - upper_left;

    int32_t pa = abs(p - left);
    int32_t pb = abs(p - up);
    int32_t pc = abs(p - upper_left);

    if(pa <= pb && pa <= pc) return left;
    if(pb <= pc) return up;
    return upper_left;
}

buffer_obj *unfilter_bytes(png_obj *png) {
    buffer_obj *IDATs = concat_IDAT(png);
    IHDR *header = create_IHDR_obj(png);

    uint32_t scanline_len = get_scanline_stride(header->width, header->color_type, header->bit_depth);
    uLongf size = header->height * scanline_len + 1;
    buffer_obj *buffer = malloc(sizeof(buffer_obj) + size);
    int result = uncompress(buffer->stream, &size, IDATs->stream, IDATs->size);
    if(result != Z_OK) {
        printf("Failed to allocate memory for uncompressed_buffer.");
        exit(-1);
    }
    free(IDATs);

    buffer->size = size;
    uint8_t bpp = get_channels(header->color_type);

    for(size_t i = 0; i < header->height; i++) {
        size_t start_row = i * scanline_len;
        uint8_t filter_type = buffer->stream[start_row];

        for(size_t j = start_row + 1; j < start_row + scanline_len; j++) {

            bool is_first_pixel = (j < start_row + 1 + bpp);
            bool is_top_row = (i == 0);
            size_t prev_y_byte = ((i - 1) * scanline_len) + 1;

            uint8_t left = is_first_pixel ? 0 : buffer->stream[j - bpp];
            uint8_t up = is_top_row ? 0 : buffer->stream[prev_y_byte];
            uint8_t upper_left = (is_first_pixel || is_top_row) ? 0 : buffer->stream[prev_y_byte - bpp];
            
            switch(filter_type) {
                case 0:
                    break;
                case 1:
                    buffer->stream[j] = buffer->stream[j] + left;
                break;
                case 2:
                    buffer->stream[j] = buffer->stream[j] + up;
                    break;
                case 3:
                buffer->stream[j] = buffer->stream[j] + floor((left + up) / 2);
                break;
                case 4:
                buffer->stream[j] = buffer->stream[j] + paeth_predictor(left, up, upper_left);
                break;
                default:
                    printf("Error not valid filter type.");
                    exit(-1);
                break;
            }
            prev_y_byte++;
        }
    }
    
    free(header);

    return buffer;
}

raw_png_obj *decode_png(const char *filename) {
    png_obj *png = read_png(filename);
    if (png == NULL) return NULL;

    buffer_obj *raw_bytes = unfilter_bytes(png);
    IHDR *header = create_IHDR_obj(png);
    raw_png_obj *raw_png = NULL;

    if (raw_bytes == NULL || header == NULL) {
        fprintf(stderr, "Failed to decode %s\n", filename);
        goto cleanup;
    }

    raw_png = malloc(sizeof(raw_png_obj) + raw_bytes->size);
    if (raw_png == NULL) {
        fprintf(stderr, "Could not allocate memory for raw_png_obj.\n");
        goto cleanup;
    }

    raw_png->HDR = *header;
    raw_png->size = raw_bytes->size;
    memcpy(raw_png->data, raw_bytes->stream, raw_bytes->size);

    cleanup:
        if (raw_bytes) free(raw_bytes);
        free(header);
        free_png_obj(&png);

    return raw_png;
}

int main(int argc, char *argv[]) {

    raw_png_obj *png = decode_png("portrait.png");

    print_pixel(png, 0, 1);

    return 0;
}