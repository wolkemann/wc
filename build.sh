#!/bin/bash

echo "Compiling main.c..."
gcc.exe main.c hexdump.c  wstring/wstring.c -o main.exe -O2

# Check if compilation was successful
if [ $? -eq 0 ]; then
    echo "[SUCCESS] Compilation complete. Running main.exe:"
    echo "------------------------------------------------"
    ./main.exe hexdump.h
else
    echo "[ERROR] Compilation failed."
    exit 1
fi