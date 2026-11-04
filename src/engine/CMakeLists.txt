# ECS implementation is compiled as a real library so the .cpp files contribute
# to the final binary. The headers remain exposed to clients through the PUBLIC include dir.
add_library(engine_ecs STATIC
    ${PROJECT_SOURCE_DIR}/src/engine/ecs/registry.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/ecs/timer.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/config/config_loader.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/render/draw_list.cpp
)
add_library(smash::engine_ecs ALIAS engine_ecs)

target_include_directories(engine_ecs PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_features(engine_ecs PUBLIC cxx_std_20)
target_link_libraries(engine_ecs PUBLIC Threads::Threads)
target_link_libraries(engine_ecs PRIVATE nlohmann_json::nlohmann_json)