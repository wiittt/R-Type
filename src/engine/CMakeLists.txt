# Header-only ECS: no external dependency, used by the server AND the client.
# Headers: ${PROJECT_SOURCE_DIR}/include/engine/ecs/
# In code: #include "engine/ecs/registry.hpp"
add_library(engine_ecs INTERFACE)
add_library(smash::engine_ecs ALIAS engine_ecs)

target_include_directories(engine_ecs INTERFACE ${PROJECT_SOURCE_DIR}/include)
target_compile_features(engine_ecs INTERFACE cxx_std_20)
target_link_libraries(engine_ecs INTERFACE Threads::Threads)