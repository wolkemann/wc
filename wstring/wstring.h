#ifndef W_STRING_H
#define W_STRING_H
/**
 * @brief Defines the trimming behavior for the strtrim function.
 * @param TRIM_START trims only whitespace on the left of the string.
 * @param TRIM_END trims only whitespace on the right of the string.
 * @param TRIM_BOTH trims both left and right part of the string.
 * 
 */
enum TRIM_MODE { 
    TRIM_START, 
    TRIM_END, 
    TRIM_BOTH 
};
/**
 * @brief Trims leading and trailing whitespace and newlines from a string.
 * When trimming only the left side, this will leave in place \n coming from the right side.
 * if trimming the right side or both, \n coming from the right side are removed.
 * This function uses memmove to shift the trimmed string ath the address of `char *str`,
 * which should be the start of the array passed.
 * 
 * @param str   Pointer to the null-terminated string to modify in-place.
 * @param mode  The trimming mode (TRIM_START, TRIM_END, or TRIM_BOTH).
 * @returns      A pointer to the start of the modified string (`str`).
 */
char* strtrim(char *str, enum TRIM_MODE mode);

/**
 * @brief Checks if the characters in `*str_test` are also present at the end of `*str`.
 * The function gets the starting point of the check by decrementing the pointer to the null-terminator
 * of `*str` by the size of `*str_test`, then iterates until the characters are not equal.
 * 
 * @param str       Pointer to the string.
 * @param str_test  Pointer to the string to test against the end of `*str`.
 * @returns         `0` if the check fails, `1` otherwise.
 */
int strend(char *str, char *str_test);

#endif