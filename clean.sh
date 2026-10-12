#!/bin/bash

# Delete the executables and the build folder
cmake --build build --target clean 2>/dev/null || true
cmake -E rm -rf build
cmake -E rm -f CMakeUserPresets.json