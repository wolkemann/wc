#include "wpng/wpng.h"





int main(int argc, char *argv[]) {

    raw_png_obj *png = decode_png("portrait.png");

    print_pixel(png, 126, 127);

    return 0;
}