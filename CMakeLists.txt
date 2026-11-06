cmake_minimum_required(VERSION 3.17)

project(SuperSmashType LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Dependencies installed by conan (see conanfile.txt).
find_package(asio REQUIRED)
find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System Audio)
find_package(Threads REQUIRED)
find_package(nlohmann_json REQUIRED)

# The engine and the protocol first: server and client link against them
add_subdirectory(src/engine)
add_subdirectory(src/protocol)
add_subdirectory(src/server)
add_subdirectory(src/client)  # add Audio when you need sound