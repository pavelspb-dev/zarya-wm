#!/bin/bash
Xephyr -br -ac -noreset -screen 1800x800 :87 2>/dev/null &
XEPHYR_PID=$!
sleep 1.5
DISPLAY=:87 build/zaryawm &
ZARYAWM_PID=$!
sleep 0.2
echo "Запуск терминалов"
DISPLAY=:87 alacritty &
TERM1_PID=$!
DISPLAY=:87 alacritty &
TERM2_PID=$!
wait "$ZARYAWM_PID"
kill "$TERM1_PID"
kill "$TERM2_PID"
kill "$XEPHYR_PID"
