#ifndef W_PNG_H
#define W_PNG_H

#include <stddef.h>
#include <stdint.h>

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

typedef struct raw_png_obj {
    IHDR HDR;
    size_t size;
    uint8_t data[];
} raw_png_obj;

/**
 * Decodes a PNG that is already in memory. The caller keeps ownership of `data`.
 * Returns NULL on failure. Free the result with `free_raw_png`.
 */
raw_png_obj *decode_png_from_memory(const uint8_t *data, size_t size);

/**
 * Reads a PNG file and decodes it. Returns NULL on failure.
 * Free the result with `free_raw_png`.
 */
raw_png_obj *decode_png(const char *filename);

void free_raw_png(raw_png_obj *png);

void print_pixel(const raw_png_obj *png, uint32_t x, uint32_t y);

#endif