#include "hexdump.h"
#include <stdio.h>
#include <ctype.h>

#define HEX_LINES 16
#define HEX_BYTE_PADD 8

static void _print_red_dot(unsigned char * s) {
    printf("\033[1;33m");
    printf("%s", s);
    printf("\033[0m");
}

void hexdump(unsigned char *s, int size) {
   
    for(int i = 0; i < size; i += HEX_LINES) {

        for(int j = i; j < i + HEX_LINES; j++) {
            j < size ? printf("%02X ", s[j]) : printf("## ");
            if((j + 1) % HEX_BYTE_PADD == 0) printf(" ");

        }

        if(i % HEX_LINES == 0) {
            printf("|");

            for(int j = i; j< i + HEX_LINES; j++) {

                if(j < size) {
                    isprint(s[j]) ? printf("%c", s[j]) : _print_red_dot(".");
                } else {
                    _print_red_dot(".");
                }
            }
        }
        printf("|\n");
    }
}