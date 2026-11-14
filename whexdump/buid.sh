#!/bin/bash

echo "Compiling main.c..."
gcc.exe main.c whexdump/whexdump.c -o whexdump.exe -O2

# Check if compilation was successful
if [ $? -eq 0 ]; then
    echo "[SUCCESS] Compilation complete."
else
    echo "[ERROR] Compilation failed."
    exit 1
fi