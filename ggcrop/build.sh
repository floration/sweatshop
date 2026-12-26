#!/bin/sh
# Builds ggcrop on Linux itself. Needs only g++ (or clang++). The finished ggcrop_linux next to this comes from build.bat.
cd "$(dirname "$0")" || exit 1
${CXX:-g++} -std=c++17 -O2 -pthread -Isrc -o ggcrop src/main.cpp && echo BUILD OK
