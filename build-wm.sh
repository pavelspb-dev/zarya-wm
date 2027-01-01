#!/bin/bash
mkdir -p build
gcc -Wall -Wextra -Werror -std=c23 \
    -Isrc \
    src/main.c \
    src/wm.c \
    src/ewmh.c \
    src/eventctl.c \
    src/windowctl.c \
    src/visual.c \
    $(pkg-config --cflags --libs xcb) \
    $(pkg-config --libs xcb) \
    -o build/zaryawm
