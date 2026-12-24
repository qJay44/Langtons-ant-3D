@echo off

cmake -S . -B Build\\Debug -D CMAKE_EXPORT_COMPILE_COMMANDS=ON -D CMAKE_BUILD_TYPE=Debug
cmake --build Build\\Debug --config Debug -j
copy /Y "Build\\Debug\\compile_commands.json" .
if not exist Build\\spv mkdir Build\\spv
.\\Build\\Debug\\Run\\MyProject.exe %1

