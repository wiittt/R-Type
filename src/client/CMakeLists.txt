set(TARGET_CLIENT r-type_client)

set(SRC_CLIENT
    ${PROJECT_SOURCE_DIR}/src/client/client.cpp
    ${PROJECT_SOURCE_DIR}/src/client/Assets.cpp
    ${PROJECT_SOURCE_DIR}/src/client/Audio.cpp
    ${PROJECT_SOURCE_DIR}/src/client/Background.cpp
    ${PROJECT_SOURCE_DIR}/src/client/CharacterSelect.cpp
    ${PROJECT_SOURCE_DIR}/src/client/ClientMessages.cpp
    ${PROJECT_SOURCE_DIR}/src/client/Colors.cpp
    ${PROJECT_SOURCE_DIR}/src/client/Controls.cpp
    ${PROJECT_SOURCE_DIR}/src/client/Hud.cpp
    ${PROJECT_SOURCE_DIR}/src/client/Input.cpp
    ${PROJECT_SOURCE_DIR}/src/client/ScreenShake.cpp
    ${PROJECT_SOURCE_DIR}/src/client/Screens.cpp
    ${PROJECT_SOURCE_DIR}/src/client/SnapshotSounds.cpp
    ${PROJECT_SOURCE_DIR}/src/client/SpriteRenderer.cpp
    ${PROJECT_SOURCE_DIR}/src/client/Views.cpp
    ${PROJECT_SOURCE_DIR}/src/client/World.cpp
)

add_executable(${TARGET_CLIENT} ${SRC_CLIENT})

# Binary at the root of the repository
set_target_properties(${TARGET_CLIENT}
    PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "$<1:${PROJECT_SOURCE_DIR}>"
)

target_include_directories(${TARGET_CLIENT} PRIVATE ${PROJECT_SOURCE_DIR}/include)

# The network goes through engine_network: no direct Asio here.
# engine_render carries SFML (SFML::Graphics/Window/System come with it).
target_link_libraries(${TARGET_CLIENT} PRIVATE
    smash_protocol
    smash_game
    engine_core
    engine_network
    engine_render
    Threads::Threads
    SFML::Audio
)