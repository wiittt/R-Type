#!/usr/bin/env bash
set -e

# First time only: detect the default conan profile
conan profile detect --exist-ok

# Install dependencies with conan (C++20 like the project: SFML 3 refuses an older standard)
conan install . --output-folder=build --build=missing -s build_type=Release -s compiler.cppstd=20 \
    -c tools.system.package_manager:mode=install \
    -c tools.system.package_manager:sudo=True

# Configure and build with cmake
# BUILD_CLIENT=ON: build_tests.sh turns the client off in the same build/ folder
cmake -B build -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE=build/conan_toolchain.cmake -DBUILD_CLIENT=ON
cmake --build build -j