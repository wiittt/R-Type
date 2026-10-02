set(TARGET_ENGINE r-type_engine)

set(SRC_ENGINE
    ${PROJECT_SOURCE_DIR}/src/engine/engine.cpp
)

add_executable(${TARGET_ENGINE} ${SRC_ENGINE})

set_target_properties(${TARGET_ENGINE}
    PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "$<1:${PROJECT_SOURCE_DIR}>"
)

list(APPEND CMAKE_PREFIX_PATH "/usr/local")
find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System)

target_link_libraries(${TARGET_ENGINE} PRIVATE
    SFML::Graphics
    SFML::Window
    SFML::System
)

if(WIN32)
    target_compile_definitions(${TARGET_ENGINE} PRIVATE _WIN32_WINNT=0x0A00)
endif()