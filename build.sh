#!/bin/sh
# build.sh: makes d3d12.dll (needs x86_64-w64-mingw32-g++, brew install mingw-w64)
cd "$(dirname "$0")" && x86_64-w64-mingw32-g++ -std=c++17 -shared -O1 -static -w src/d3d12.cpp src/d3d12.def -o d3d12.dll -ldxguid && echo "d3d12.dll made"
