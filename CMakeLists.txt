cmake_minimum_required(VERSION 3.17)

project(SuperSmashType LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Build only what you need: the server does not need SFML.
option(BUILD_SERVER "Build the server" ON)
option(BUILD_CLIENT "Build the client (needs SFML)" ON)
option(BUILD_TESTS "Build the tests (run them with ctest)" OFF)
option(SANITIZERS "ASan + UBSan on the tests" OFF)
option(BUILD_GAME2 "Build the second game (Blast Grid) on the same engine" ON)

# Dependencies installed by conan (see conanfile.txt).
find_package(asio REQUIRED)
if(BUILD_CLIENT)
    find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System Audio)
endif()
find_package(Threads REQUIRED)
find_package(nlohmann_json REQUIRED)

# Layers, bottom to top: engine -> game rules -> protocol -> server / client
add_subdirectory(src/engine)
add_subdirectory(src/game)
add_subdirectory(src/protocol)
if(BUILD_SERVER)
    add_subdirectory(src/server)
endif()
if(BUILD_CLIENT)
    add_subdirectory(src/client)
endif()
if(BUILD_GAME2)
    add_subdirectory(game2)
endif()
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
