#include <string.h>
#include "wstring.h"

char* strtrim(char *str, enum TRIM_MODE mode) {

    char *str_startptr = str;
    char *str_endptr = strchr(str, '\0') - 1;
    size_t new_l;

    if(mode == TRIM_START || mode == TRIM_BOTH) {
        while(*str_startptr == ' ') {
            str_startptr++;
        }
    }
    if(mode == TRIM_END || mode == TRIM_BOTH) {
        while(*str_endptr == ' ' || *str_endptr == '\n') {
            *str_endptr = '\0';
            str_endptr--;
        }
    }

    new_l = strlen(str_startptr) + 1;
    memmove(str, str_startptr, new_l);

    return str;
}

int strend(char *str, char *str_test) {

    if(str == NULL || str_test == NULL) return 0;

    const char *end = strchr(str, '\0');
    size_t str_size = end - str;
    size_t str_test_size = strlen(str_test);

    if(str_size < str_test_size) return 0;

    end -= str_test_size;

    for(size_t i = 0; i < str_test_size; i++) {
        if (end[i] != str_test[i]) return 0;
    }

    return 1;
}