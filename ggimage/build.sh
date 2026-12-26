#!/bin/sh
# Builds ggimage on Linux itself. Needs only g++ (or clang++). The finished ggimage_linux next to this comes from build.bat.
cd "$(dirname "$0")" || exit 1
${CXX:-g++} -std=c++17 -O2 -pthread -Isrc -o ggimage src/main.cpp && echo BUILD OK
