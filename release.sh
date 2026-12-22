#!/bin/bash

set -e
cmake -S . -B Build/Release -D CMAKE_EXPORT_COMPILE_COMMANDS=ON -D CMAKE_BUILD_TYPE=Release
cmake --build Build/Release --config Release -j
ln -sf Build/Release/compile_commands.json .
mkdir -p Build/spv
./Build/Release/Run/MyProject "$1"

