#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum TRIM_MODE { TRIM_START, TRIM_END, TRIM_BOTH };

/**
 * @brief Trims leading and trailing whitespace and newlines from a string.
 * 
 * @param str   Pointer to the null-terminated string to modify in-place.
 * @param size  The maximum size of the buffer (to prevent overflows).
 * @param mode  The trimming mode (TRIM_START, TRIM_END, or TRIM_BOTH).
 * @return      A pointer to the start of the modified string (`str`).
 */
char* strtrim(char *str, size_t size, enum TRIM_MODE mode) {

    char *str_startptr = str;
    char *str_endptr = strchr(str, '\0');

    printf("str_start: %p\nstr_end: %p\nstring before trim: %s| <- end\n\n", str_startptr, str_endptr, str);

    if(mode == TRIM_START || mode == TRIM_BOTH) {
        while(*str_startptr == ' ' || *str_endptr != '\0') {
            str_startptr++;
        }
    }

    if(mode == TRIM_END || mode == TRIM_BOTH) {
        while(*str_endptr == ' ' || *str_endptr == '\n' || *str_endptr == '\0') {
            *str_endptr = '\0';
            str_endptr--;
        }
    }

    // todo: copy only the size of the trimmed string
    memmove(str, str_startptr, size);

    printf("str after trim: %s| <-end\nstr_start: %p\n", str, str);

    return str;
}



int main(int argc, char *argv[]) {

    char buff[62];

    fgets(buff, 62, stdin);

    strtrim(buff, 62, TRIM_BOTH);

    return 0;
}