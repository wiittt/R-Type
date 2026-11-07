# ---------------------------------------------------------------------------
# engine_core : ECS, physics, config, render CONTRACT (draw list).
# No SFML, no Asio: the server and the tests build with it alone.
# ---------------------------------------------------------------------------
add_library(engine_core STATIC
    ${PROJECT_SOURCE_DIR}/src/engine/ecs/registry.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/ecs/timer.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/ecs/systems.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/config/config_loader.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/render/draw_list.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/render/camera.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/metrics/metrics.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/assets/asset_table.cpp
    ${PROJECT_SOURCE_DIR}/src/game/item_systems.cpp
    ${PROJECT_SOURCE_DIR}/src/game/items_config.cpp
)
add_library(smash::engine_core ALIAS engine_core)

target_include_directories(engine_core PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_features(engine_core PUBLIC cxx_std_20)
target_link_libraries(engine_core PUBLIC Threads::Threads)
target_link_libraries(engine_core PRIVATE nlohmann_json::nlohmann_json)

add_library(engine_ecs ALIAS engine_core)
add_library(smash::engine_ecs ALIAS engine_core)

# engine_network : Asio encapsulation (packets, client/server sockets).
add_library(engine_network STATIC
    ${PROJECT_SOURCE_DIR}/src/engine/network/NetworkClient.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/network/NetworkServer.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/network/Packet.cpp
)
add_library(smash::engine_network ALIAS engine_network)

target_include_directories(engine_network PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_features(engine_network PUBLIC cxx_std_20)
target_link_libraries(engine_network PUBLIC engine_core asio::asio Threads::Threads)

# engine_render : SFML encapsulation (client side). 
if(TARGET SFML::Graphics)
    add_library(engine_render INTERFACE)
    add_library(smash::engine_render ALIAS engine_render)
    target_link_libraries(engine_render INTERFACE
        engine_core SFML::Graphics SFML::Window SFML::System)
endif()
