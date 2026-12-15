#!/bin/sh
# Linux / BSD build (X11 + Vulkan loader at runtime). Needs g++ and the X11 development headers (libx11-dev).
# Uses the SPIR-V already compiled into src/spv by build.bat (or recompiles it if glslc is on the PATH).
cd "$(dirname "$0")" || exit 1
if command -v glslc >/dev/null 2>&1; then
  mkdir -p src/spv
  for f in shaders/*.vert shaders/*.frag; do glslc --target-env=vulkan1.0 -O -mfmt=c -o "src/spv/$(basename "$f").inc" "$f" || exit 1; done
fi
g++ -std=c++17 -O2 -Ivkheaders -Isrc -o gqpaint src/main.cpp -lX11 -ldl -pthread && echo "BUILD OK"
