#include "hexdump.h"
#include <stdio.h>
#include <ctype.h>

#define BYTES_BLOCK 8
#define BYTES_IN_LINES 2

static void _print_red(unsigned char * s) {
    printf("\033[1;91m");
    printf("%s", s);
    printf("\033[0m");
}

static void _print_yellow(unsigned char * s) {
    printf("\033[1;33m");
    printf("%s", s);
    printf("\033[0m");
}

void hexdump(unsigned char *s, int size, unsigned int b_block, unsigned int bb_lines, int save) {

    if(b_block == 0) b_block = BYTES_BLOCK;
    if(bb_lines== 0) bb_lines = BYTES_IN_LINES;

    int lines = b_block * bb_lines;
    FILE *file = NULL;

    file = fopen("hexdump.txt", "w+");
   
    for(int i = 0; i < size; i += lines) {

        for(int j = i; j < i + lines; j++) {
            if(j < size) {
                printf("%02X ", s[j]);
                if(save) fprintf(file, "%02X ", s[j]);
            } else {
                printf("## ");
                if(save) fprintf(file, "## ");
            }
            if((j + 1) % b_block == 0) {
                printf(" ");
                if(save) fprintf(file, " ");
            }

        }

        if(i % lines == 0) {
            _print_yellow("|");
            if(save) fprintf(file, "|");

            for(int j = i; j< i + lines; j++) {

                if(j < size) {
                    if(isprint(s[j])) {
                        printf("%c", s[j]);
                        if(save) fprintf(file, "%c", s[j]);

                    } else {
                        _print_red(".");
                        if(save) fprintf(file, ".");
                    }
                } else {
                    _print_red(".");
                    if(save) fprintf(file, ".");
                }
                if((j + 1) % b_block == 0) {
                    _print_yellow("|");
                    if(save) fprintf(file, "|");
                }
            }
        }
        printf("\n");
        if(save) fprintf(file, "\n");
    }

    fclose(file);
}