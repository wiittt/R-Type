#!/usr/bin/env bash
set -e

# First time only: detect the default conan profile
conan profile detect --exist-ok

# Install dependencies with conan
conan install . --output-folder=build --build=missing -s build_type=Release \
    -c tools.system.package_manager:mode=install \
    -c tools.system.package_manager:sudo=True

# Configure and build with cmake
cmake -B build -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE=build/conan_toolchain.cmake
cmake --build build -j