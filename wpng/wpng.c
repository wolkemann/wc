#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "wpng.h"

#define PNG_H_SIZE 8
#define PNG_CHUNK_PART 4
#define PNG_CHUNK_FIXED_SIZE (PNG_CHUNK_PART * 3)
#define PNG_CRITICAL_CHUNKS_NUM 4
#define PNG_IHDR_SIZE 13

static const uint8_t PNG_SIGNATURE[8] = { 0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A };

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

/**
 * @brief Converts a binary value to an integer. It works only on big-endian
 * since it shifits the bits towards <<. To use only for this library since
 * the PNG follows the big-endian notation.
 *
 * @param byte  `uint8_t []` byte/s to read.
 * @param size  `size_t` size of the array to read.
 * @returns      `size_t`.
 *
 */
static size_t binToInt(const uint8_t byte[], size_t size) {

    size_t len = 0;
    for(size_t i = 0; i < size; i++) len = len << 8 | byte[i];

    return len;
}

/**
 * @brief returns the number of channels `(RGBA)` or grayscale according to the color type.
 *
 * @param color_type `COLOR_TYPE` the color type inside the `IHDR` chunk.
 * @returns `uint32_t`.
 */
static uint32_t get_channels(COLOR_TYPE color_type) {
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
            fprintf(stderr, "Invalid color type.\n");
            exit(-1);
        break;
    }

    return channels;
}

/**
 * @brief A scanline stride is the byte length of a single pixel row. To get it we need the pixel width, the pixel channels and bit_depth
 * (found in  the `IHDR` chunk). First we get the bits per row by multiplying the width the channels and the bit_depth, since each pixel
 * has from 1 to 4 channel and then each channels has an X amount of bits according to the bit depth (1-2-4-8-16 bits). To get the bytes
 * we need after to divide for 8 and add 1 byte for the filter type. We also add + 7 bits padding in case of 1 bith depth.
 *
 * @param width `uint32_t` pixel width.
 * @param color_type `COLOR_TYPE` the color type inside the `IHDR` chunk.
 * @param bit_depth `uint32_t` bit depth per channel inside the `IHDR` chunk.
 *
 * @returns `uint32_t` bytes per row including 1 bytes for the filter.
 */
static uint32_t get_scanline_stride(uint32_t width, COLOR_TYPE color_type, uint32_t bit_depth) {

    uint32_t channels = get_channels(color_type);
    uint32_t bits_per_row = width * channels * bit_depth;
    return ((bits_per_row + 7) / 8) + 1;
}

/**
 * @brief paeth_predictor utils function for filtering as specificied in: https://www.w3.org/TR/PNG-Filters.html.
 *
 * @param left `uint32_t` the byte on the left used for filtering and unfiltering.
 * @param up `uint32_t` the byte directly on the upper row for filtering and unfiltering.
 * @param upper_left `uint32_t` the byte on the upper left row for filtering ad unfiltering.
 *
 * @returns `uint8_t` the byte unfiltered byte value.
 */
static uint8_t paeth_predictor(int32_t left, int32_t up, int32_t upper_left) {

    int32_t p = left + up - upper_left;

    int32_t pa = abs(p - left);
    int32_t pb = abs(p - up);
    int32_t pc = abs(p - upper_left);

    if(pa <= pb && pa <= pc) return left;
    if(pb <= pc) return up;
    return upper_left;
}

/**
 * @brief Create an abstraction of the IHDR chunk, which contains general information about the png.
 *
 * @param png `png_obj *` the png object where you map the IHDR chunk.
 *
 * @returns `IHDR *` a pointer to the created IHDR struct type, or NULL if the chunk is missing or invalid.
 */
static IHDR *create_IHDR_obj(png_obj *png) {

    chunk *IHDR_c = NULL;
    IHDR *IHDR_obj = NULL;

    for(size_t i = 0; i < png->chunks_count; i++) {
        if(memcmp(png->chunks[i]->type, "IHDR", PNG_CHUNK_PART) != 0) continue;
        IHDR_c = png->chunks[i];
        break;
    }
    if(IHDR_c == NULL) {
        fprintf(stderr, "IHDR not present in png_obj.\n");
        return NULL;
    }
    if(binToInt(IHDR_c->length, PNG_CHUNK_PART) < PNG_IHDR_SIZE) {
        fprintf(stderr, "IHDR chunk is too short.\n");
        return NULL;
    }

    IHDR_obj = malloc(sizeof(IHDR));
    if(IHDR_obj == NULL) {
        fprintf(stderr, "Could not allocate memory for IHDR_obj.\n");
        return NULL;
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
    c_data += 1;
    IHDR_obj->inter_method = binToInt(c_data, 1);

    return IHDR_obj;
}

/**
 * @brief function to concatenate the `IDAT` chunks for uncompressing them with zlib.
 *
 * @param png `png_obj *` the png object where the `IDAT` chunks are.
 *
 * @returns `buffer_obj` a struct with the concatenated bytes and the total size.
 */
static buffer_obj *concat_IDAT(png_obj *png) {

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
        fprintf(stderr, "Could not allocate memory for IDAT_stream.\n");
        exit(-1);
    }
    offset_stream = IDATs->stream;
    IDATs->size = bytes_size;

    for(size_t i = 0; i < chunks_count; i++) {
        if(memcmp(chunks[i]->type, "IDAT", PNG_CHUNK_PART) != 0) continue;
        chunk *c = chunks[i];
        size_t c_length = binToInt(c->length, PNG_CHUNK_PART);

        memcpy(offset_stream, c->data, c_length);
        offset_stream += c_length;
    }

    return IDATs;
}

/**
 * @brief checks if the passed buffer is a png using the PNG signature as stated in the wikipedia page: https://en.wikipedia.org/wiki/PNG#File_header.
 *
 * @param buffer `const uint8_t *` the buffer to analyze.
 * @param size `size_t` the size of the buffer.
 *
 * @returns `bool` `true` if the buffer starts with the PNG signature.
 */
static bool is_png(const uint8_t *buffer, size_t size) {
    return size >= PNG_H_SIZE && memcmp(buffer, PNG_SIGNATURE, PNG_H_SIZE) == 0;
}

/**
 * @brief function to free from memory the `png_obj` created with the `parse_png` function.
 *
 * @param png `png_obj **` the png object to free. It is set to NULL afterwards.
 */
static void free_png_obj(png_obj **png) {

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
 * @brief Creates an abstraction defined in the struct type `png_obj` of the png data. It represents the png before uncompressing and unfiltering.
 *
 * @param data `const uint8_t *` the png bytes.
 * @param size `size_t` the number of bytes in `data`.
 *
 * @returns `png_obj *` the parsed png, or NULL if the data is not a valid png.
 */
static png_obj *parse_png(const uint8_t *data, size_t size) {

    if(!is_png(data, size)) {
        fprintf(stderr, "Data is not a png.\n");
        return NULL;
    }

    png_obj *new_png = malloc(sizeof(png_obj));
    if(new_png == NULL) {
        fprintf(stderr, "Failed to allocate memory for png_obj.\n");
        return NULL;
    }

    memcpy(new_png->header, data, PNG_H_SIZE);
    size_t offset = PNG_H_SIZE;

    /*
    The critical chunks are 4, so the array starts with room for 4 chunk
    pointers and doubles its capacity whenever it gets full.
    */
    size_t capacity = PNG_CRITICAL_CHUNKS_NUM;
    new_png->chunks_count = 0;
    new_png->chunks = malloc(capacity * sizeof(chunk *));

    if(new_png->chunks == NULL) {
        fprintf(stderr, "Failed to allocate memory for new_png->chunks.\n");
        free(new_png);
        return NULL;
    }

    while(offset + PNG_CHUNK_FIXED_SIZE <= size) {

        size_t chunk_size = binToInt(&data[offset], PNG_CHUNK_PART);

        /* the chunk data and its CRC must fit in what is left of the buffer */
        if(chunk_size > size - offset - PNG_CHUNK_FIXED_SIZE) {
            fprintf(stderr, "Chunk length goes past the end of the data.\n");
            free_png_obj(&new_png);
            return NULL;
        }

        if(new_png->chunks_count == capacity) {
            capacity *= 2;
            chunk **grown = realloc(new_png->chunks, capacity * sizeof(chunk *));
            if(grown == NULL) {
                fprintf(stderr, "Failed to grow the chunks array.\n");
                free_png_obj(&new_png);
                return NULL;
            }
            new_png->chunks = grown;
        }

        chunk *c = malloc(sizeof(chunk) + chunk_size + PNG_CHUNK_PART);
        if(c == NULL) {
            fprintf(stderr, "Failed to allocate memory for chunk.\n");
            free_png_obj(&new_png);
            return NULL;
        }

        /* creating chunks
        4 bytes length | 4 bytes type | variable bytes for data | 4 bytes for crc
        */
        memcpy(c, &data[offset], PNG_CHUNK_FIXED_SIZE + chunk_size);
        offset += PNG_CHUNK_FIXED_SIZE + chunk_size;

        new_png->chunks[new_png->chunks_count] = c;
        new_png->chunks_count++;

        if(memcmp(c->type, "IEND", PNG_CHUNK_PART) == 0) {
            break;
        }
    }

    return new_png;
}

/**
 * @brief Unfilters the uncompressed IDAT big chunk according to the filter type and returns the raw pixel bytes.
 *
 * @param png `png_obj *` the png object where the `IDAT` chunks are.
 * @param header `const IHDR *` the parsed header of the same png.
 *
 * @returns `buffer_obj *` a struct type containing the buffer bytes and the total size, or NULL on failure.
 */
static buffer_obj *unfilter_bytes(png_obj *png, const IHDR *header) {
    buffer_obj *IDATs = concat_IDAT(png);

    uint32_t scanline_len = get_scanline_stride(header->width, header->color_type, header->bit_depth);
    uint32_t bits_per_pixel = get_channels(header->color_type) * header->bit_depth;
    size_t bpp = bits_per_pixel < 8 ? 1 : bits_per_pixel / 8;

    uLongf expected_size = (uLongf)header->height * scanline_len;
    uLongf size = expected_size;
    buffer_obj *buffer = malloc(sizeof(buffer_obj) + size);
    if(buffer == NULL) {
        fprintf(stderr, "Could not allocate the decompression buffer.\n");
        free(IDATs);
        return NULL;
    }

    int result = uncompress(buffer->stream, &size, IDATs->stream, IDATs->size);
    free(IDATs);
    if(result != Z_OK) {
        fprintf(stderr, "uncompress failed: %d\n", result);
        free(buffer);
        return NULL;
    }
    if(size != expected_size) {
        fprintf(stderr, "Decompressed size %lu does not match the expected %lu.\n",
                (unsigned long)size, (unsigned long)expected_size);
        free(buffer);
        return NULL;
    }

    for(size_t i = 0; i < header->height; i++) {
        size_t start_row = i * scanline_len;
        uint8_t filter_type = buffer->stream[start_row];
        bool is_top_row = (i == 0);

        for(size_t j = start_row + 1; j < start_row + scanline_len; j++) {

            bool is_first_pixel = (j < start_row + 1 + bpp);

            uint8_t left = is_first_pixel ? 0 : buffer->stream[j - bpp];
            uint8_t up = is_top_row ? 0 : buffer->stream[j - scanline_len];
            uint8_t upper_left = (is_first_pixel || is_top_row) ? 0 : buffer->stream[j - scanline_len - bpp];

            switch(filter_type) {
                case 0:
                break;
                case 1:
                    buffer->stream[j] += left;
                break;
                case 2:
                    buffer->stream[j] += up;
                break;
                case 3:
                    buffer->stream[j] += (left + up) / 2;
                break;
                case 4:
                    buffer->stream[j] += paeth_predictor(left, up, upper_left);
                break;
                default:
                    fprintf(stderr, "Invalid filter type %u in row %zu.\n", filter_type, i);
                    free(buffer);
                    return NULL;
            }
        }
    }

    /* remove the filter byte from every row */
    size_t row_bytes = scanline_len - 1;
    for(size_t i = 0; i < header->height; i++) {
        memmove(&buffer->stream[i * row_bytes],
                &buffer->stream[i * scanline_len + 1],
                row_bytes);
    }
    buffer->size = header->height * row_bytes;

    return buffer;
}

/**
 * @brief Decodes a png that is already in memory and returns the raw pixel bytes and the IHDR chunk for eventual use.
 * The caller keeps ownership of `data`. Free the result using the `free_raw_png` function.
 *
 * @param data `const uint8_t *` the png bytes.
 * @param size `size_t` the number of bytes in `data`.
 *
 * @returns `raw_png_obj *` a struct type containing the raw pixel bytes, the header metadata and the size of the raw bytes buffer, or NULL on failure.
 */
raw_png_obj *decode_png_from_memory(const uint8_t *data, size_t size) {
    if(data == NULL) return NULL;

    png_obj *png = parse_png(data, size);
    if(png == NULL) return NULL;

    buffer_obj *raw_bytes = NULL;
    raw_png_obj *raw_png = NULL;
    IHDR *header = create_IHDR_obj(png);

    if(header == NULL) goto cleanup;

    if(header->inter_method != 0) {
        fprintf(stderr, "Interlaced (Adam7) PNGs are not supported.\n");
        goto cleanup;
    }

    raw_bytes = unfilter_bytes(png, header);
    if(raw_bytes == NULL) goto cleanup;

    raw_png = malloc(sizeof(raw_png_obj) + raw_bytes->size);
    if(raw_png == NULL) {
        fprintf(stderr, "Could not allocate memory for raw_png_obj.\n");
        goto cleanup;
    }

    raw_png->HDR = *header;
    raw_png->size = raw_bytes->size;
    memcpy(raw_png->data, raw_bytes->stream, raw_bytes->size);

cleanup:
    free(raw_bytes);
    free(header);
    free_png_obj(&png);

    return raw_png;
}

/**
 * @brief Reads a png file and decodes it. Uses only the standard library to read the file.
 * Free the result using the `free_raw_png` function.
 *
 * @param filename `const char *` the file name.
 *
 * @returns `raw_png_obj *` the decoded png, or NULL on failure.
 */
raw_png_obj *decode_png(const char *filename) {
    FILE *f = fopen(filename, "rb");
    if(f == NULL) {
        fprintf(stderr, "Could not open %s.\n", filename);
        return NULL;
    }

    if(fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return NULL;
    }
    long len = ftell(f);
    if(len <= 0 || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return NULL;
    }

    uint8_t *data = malloc((size_t)len);
    if(data == NULL || fread(data, 1, (size_t)len, f) != (size_t)len) {
        fprintf(stderr, "Could not read %s.\n", filename);
        free(data);
        fclose(f);
        return NULL;
    }
    fclose(f);

    raw_png_obj *png = decode_png_from_memory(data, (size_t)len);
    free(data);
    return png;
}

/**
 * @brief frees a `raw_png_obj` returned by `decode_png` or `decode_png_from_memory`.
 *
 * @param png `raw_png_obj *` the object to free. NULL is allowed.
 */
void free_raw_png(raw_png_obj *png) {
    free(png);
}

void print_chunks_list(png_obj *png) {

    char type[5];
    memset(type, 0, 5);

    for(size_t i = 0; i < png->chunks_count; i++) {
        chunk *c = png->chunks[i];

        memcpy(type, c->type, PNG_CHUNK_PART);
        printf("----\t%s Chunk Found (%zu bytes)\t----\n", type, binToInt(c->length, PNG_CHUNK_PART));
    }
}

void print_pixel(const raw_png_obj *png, uint32_t x, uint32_t y) {
    IHDR hdr = png->HDR;
    const uint8_t *data = png->data;

    if(x >= hdr.width || y >= hdr.height) {
        printf("x must be < %u and y must be < %u.\n", hdr.width, hdr.height);
        return;
    }

    uint32_t bits_per_pixel = get_channels(hdr.color_type) * hdr.bit_depth;
    size_t bpp = bits_per_pixel < 8 ? 1 : bits_per_pixel / 8;
    size_t row_bytes = get_scanline_stride(hdr.width, hdr.color_type, hdr.bit_depth) - 1;

    size_t pixel_start = y * row_bytes + x * bpp;

    printf("Pixel at x=%u y=%u:", x, y);
    for(size_t i = 0; i < bpp; i++) {
        printf(" %u", data[pixel_start + i]);
    }
    printf("\n");
}