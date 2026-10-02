# Specify the required version of cmake
cmake_minimum_required(VERSION 3.17)

# Set the project name and the language used
project(R-Type LANGUAGES CXX)

# Set the c++ version and set this version required
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED TRUE)

# Dependencies installed by conan (see conanfile.txt)
find_package(asio REQUIRED)
find_package(Threads REQUIRED)

# Add subdirectory to find there CMakeLists.txt
add_subdirectory(src/server)
add_subdirectory(src/client)
add_subdirectory(src/engine)

# Dependencies installed by conan (see conanfile.txt)
find_package(asio REQUIRED)
find_package(Threads REQUIRED)

list(APPEND CMAKE_PREFIX_PATH "/usr/local")