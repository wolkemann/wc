#!/bin/bash

echo "Compiling main.c..."
gcc main.c wpng/wpng.c -o main.exe -O2 -lz -lSDL3

# Check if compilation was successful
if [ $? -eq 0 ]; then
    echo "[SUCCESS] Compilation complete. Running main.exe:"
    echo "------------------------------------------------"
    ./main.exe
else
    echo "[ERROR] Compilation failed."
    exit 1
fi