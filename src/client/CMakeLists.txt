set(TARGET_CLIENT r-type_client)

set(SRC_CLIENT
    ${PROJECT_SOURCE_DIR}/src/client/client.cpp
    ${PROJECT_SOURCE_DIR}/src/client/Hud.cpp
    ${PROJECT_SOURCE_DIR}/src/client/NetworkClient.cpp
    ${PROJECT_SOURCE_DIR}/src/client/SpriteRenderer.cpp
)

add_executable(${TARGET_CLIENT} ${SRC_CLIENT})

# Binary at the root of the repository
set_target_properties(${TARGET_CLIENT}
    PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "$<1:${PROJECT_SOURCE_DIR}>"
)

target_include_directories(${TARGET_CLIENT} PRIVATE ${PROJECT_SOURCE_DIR}/include)

target_link_libraries(${TARGET_CLIENT} PRIVATE
    smash_protocol
    engine_ecs
    asio::asio
    Threads::Threads
    SFML::Graphics
    SFML::Window
    SFML::System
)

# Windows: needed by Asio
if(WIN32)
    target_compile_definitions(${TARGET_CLIENT} PRIVATE _WIN32_WINNT=0x0A00)
    target_link_libraries(${TARGET_CLIENT} PRIVATE ws2_32 mswsock)
endif()