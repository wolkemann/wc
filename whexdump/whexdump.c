#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

void whexdump(unsigned char *s, size_t size, unsigned int b_block, unsigned int bb_per_lines) {

    b_block = b_block == 0 ? 8 : b_block;
    bb_per_lines = bb_per_lines == 0 ? 4 : bb_per_lines;
    int b_lines = b_block * bb_per_lines;

    unsigned char *o_buffer = NULL;
    char *start_buffer = NULL;

    size_t remaining = b_lines - (size % b_lines);
    size_t total_lines = (size + b_lines - 1) / b_lines;
    size_t buf_size = total_lines * (b_lines * 4 + bb_per_lines + remaining) + 1;

    o_buffer = malloc(buf_size);

    if(o_buffer == NULL) {
        printf("Cannot allocate memory.");
        exit(-1);
    }

     start_buffer = o_buffer;
     size_t line_start = 0;

    for(size_t i = 0; i < size; i++) {
        int high = s[i] / 16;
        int low = s[i] % 16;
        
        *o_buffer++ = high >= 10 ? 'A' + (high - 10) : high + '0';
        *o_buffer++ = low >= 10 ? 'A' + (low - 10) : low + '0';
        *o_buffer++ = ' ';

        if((i + 1) % b_block == 0) {
            *o_buffer = ' ';
            o_buffer++;
        }
        
        if(i + 1 == size && (size % b_lines != 0)) {

            for(size_t k = size; k < size + remaining; k++) {
                *o_buffer++ = '#';
                *o_buffer++ = '#';
                *o_buffer++ = ' ';

                if((k + 1) % b_block == 0) {
                    *o_buffer++ = ' ';
                }

            }
        }
        if((i + 1) % b_lines == 0 || i + 1 == size) {
            
            *o_buffer++ = '\t';
            *o_buffer++ = '|';

            for(size_t k = 0; k < b_lines; k++) {
                size_t current_idx = line_start + k;

                if(current_idx <= i) {
                    *o_buffer++ = isprint(s[current_idx])? s[current_idx] : '.';
                } else {
                    *o_buffer++ = '#';
                }

                if((k + 1) % b_block == 0) *o_buffer++ = '|';
            }
            *o_buffer++ = '\n';
            line_start = i + 1;
        }
    }
    *o_buffer = '\0';

    printf("%s", start_buffer);
    free(start_buffer);
}