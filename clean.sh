#!/bin/bash

# Delete the executables and the build folder
cmake --build build --target clean       # Do this command to clean the executables
cmake -E rm -rf build                    # Do this command to clean the build folder
rm CMakeUserPresets.json