@echo off
conan profile detect --exist-ok
conan install . --output-folder=build --build=missing -s build_type=Release || exit /b 1
cmake -B build -DCMAKE_TOOLCHAIN_FILE=build/conan_toolchain.cmake || exit /b 1
cmake --build build --config Release -j || exit /b 1