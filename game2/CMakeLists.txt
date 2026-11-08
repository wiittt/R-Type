add_library(blastgrid_game STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/game/Systems.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/game/Arena.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/protocol/Protocol.cpp
)

target_include_directories(blastgrid_game PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(blastgrid_game PUBLIC cxx_std_20)
target_link_libraries(blastgrid_game PUBLIC engine_core engine_network)
target_link_libraries(blastgrid_game PRIVATE nlohmann_json::nlohmann_json)

add_executable(blastgrid_server
    ${CMAKE_CURRENT_SOURCE_DIR}/src/server/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/server/BlastServer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/server/HandlePackets.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/server/SendPackets.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/server/HandleWorld.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/server/HandleBombs.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/server/HandleMatch.cpp
)

set_target_properties(blastgrid_server
    PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "$<1:${PROJECT_SOURCE_DIR}>"
)

target_link_libraries(blastgrid_server PRIVATE
    blastgrid_game
    engine_core
    engine_network
    Threads::Threads
)

if(TARGET engine_render)
    add_executable(blastgrid_client
        ${CMAKE_CURRENT_SOURCE_DIR}/src/client/main.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/client/BlastClient.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/client/ClientNetwork.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/client/ClientRender.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/client/ClientAudio.cpp
    )

    set_target_properties(blastgrid_client
        PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "$<1:${PROJECT_SOURCE_DIR}>"
    )

    target_link_libraries(blastgrid_client PRIVATE
        blastgrid_game
        engine_core
        engine_network
        engine_render
        SFML::Audio
        Threads::Threads
    )
endif()
