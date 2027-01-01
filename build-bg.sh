#!/bin/bash
mkdir -p build
gcc -Wall -Wextra -Werror -std=c23 \
    -ljpeg \
    -Izarya-bg \
    zarya-bg/main.c \
    $(pkg-config --cflags --libs libjpeg xcb) \
    -o build/zarya-bg
