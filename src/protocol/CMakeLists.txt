# The Smash messages (opcodes, snapshot), written in the engine's Packets
add_library(smash_protocol STATIC
    ${PROJECT_SOURCE_DIR}/src/protocol/Protocol.cpp
)
add_library(smash::protocol ALIAS smash_protocol)

target_include_directories(smash_protocol PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_features(smash_protocol PUBLIC cxx_std_20)
target_link_libraries(smash_protocol PUBLIC engine_network)
