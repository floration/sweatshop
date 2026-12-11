#!/bin/sh
# cross-build from Linux with mingw-w64
cd "$(dirname "$0")" && x86_64-w64-mingw32-g++ -std=c++17 -O2 -Wall -Wextra -Wno-missing-field-initializers -Wno-cast-function-type -Wno-misleading-indentation -static -mwindows -Ivkheaders -o murk.exe src/main.cpp -lws2_32 -lwinmm -lgdi32 -luser32 -ladvapi32
