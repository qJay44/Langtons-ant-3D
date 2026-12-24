@echo off

cmake -S . -B Build\\Release -D CMAKE_EXPORT_COMPILE_COMMANDS=ON -D CMAKE_BUILD_TYPE=Release
cmake --build Build\\Release --config Release -j
copy /Y "Build\\Release\\compile_commands.json" .
if not exist Build\\spv mkdir Build\\spv
.\\Build\\Release\\Run\\MyProject.exe %1

