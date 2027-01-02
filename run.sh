#!/bin/bash
Xephyr -br -ac -noreset -screen 1800x800 :87 2>/dev/null &
XEPHYR_PID=$!
sleep 1.5
DISPLAY=:87 build/zaryawm &
ZARYAWM_PID=$!
sleep 0.2
DISPLAY=:87 build/zarya-bg bg/stdbg.jpg &
BG_PID=$!
sleep 1.2
DISPLAY=:87 alacritty &
APP_PID=$!
wait "$ZARYAWM_PID"
kill "$APP_PID" 2>/dev/null
kill "$BG_PID" 2>/dev/null
kill "$XEPHYR_PID" 2>/dev/null
