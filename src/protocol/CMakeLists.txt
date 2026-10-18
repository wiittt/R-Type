# Protocol shared by the server AND the client. Spec: docs/Protocol.md
# In code: #include "protocol/Protocol.hpp"
add_library(smash_protocol STATIC
    ${PROJECT_SOURCE_DIR}/src/protocol/Packet.cpp
    ${PROJECT_SOURCE_DIR}/src/protocol/Protocol.cpp
)
add_library(smash::protocol ALIAS smash_protocol)

target_include_directories(smash_protocol PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_features(smash_protocol PUBLIC cxx_std_20)
