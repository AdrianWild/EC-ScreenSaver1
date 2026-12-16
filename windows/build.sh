#!/bin/sh
# Builds windows/build/LightLeak.scr (64-bit Windows) with mingw-w64.
#   macOS:  brew install mingw-w64        Debian/Ubuntu:  sudo apt install mingw-w64
#   Windows: run it from an MSYS2 MinGW64 shell.
set -e
cd "$(dirname "$0")"
P=${MINGW_PREFIX:-x86_64-w64-mingw32}
mkdir -p build
$P-windres light-leak.rc -O coff -o build/light-leak_res.o
$P-gcc -std=c99 -O2 -Wall -mwindows -static light-leak.c build/light-leak_res.o \
  -lopengl32 -lgdi32 -luser32 -o build/LightLeak.scr
$P-strip build/LightLeak.scr
echo "Built: windows/build/LightLeak.scr"
