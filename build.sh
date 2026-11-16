#!/bin/bash

echo "Compiling main.c..."
gcc.exe main.c -o main.exe -O2
chmod +x main.exe

# Check if compilation was successful
if [ $? -eq 0 ]; then
    echo "[SUCCESS] Compilation complete. Running main.exe:"
    echo "------------------------------------------------"
    ./main.exe
else
    echo "[ERROR] Compilation failed."
    exit 1
fi