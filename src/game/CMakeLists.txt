# The Smash rules on top of the engine: game components, input system, registration, match rules, items.
# Depends on engine_core only (no SFML, no Asio): the server links it as is.
add_library(smash_game STATIC
    ${PROJECT_SOURCE_DIR}/src/game/game_systems.cpp
    ${PROJECT_SOURCE_DIR}/src/game/rules.cpp
    ${PROJECT_SOURCE_DIR}/src/game/item_systems.cpp
    ${PROJECT_SOURCE_DIR}/src/game/items_config.cpp
)
add_library(smash::game ALIAS smash_game)

target_include_directories(smash_game PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_features(smash_game PUBLIC cxx_std_20)
target_link_libraries(smash_game PUBLIC engine_core)
target_link_libraries(smash_game PRIVATE nlohmann_json::nlohmann_json)
