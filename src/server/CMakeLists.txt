set(TARGET_SERVER r-type_server)

set(SRC_SERVER
    ${PROJECT_SOURCE_DIR}/src/server/server.cpp
    ${PROJECT_SOURCE_DIR}/src/server/room/Room.cpp
    ${PROJECT_SOURCE_DIR}/src/server/room/RoomManager.cpp
    ${PROJECT_SOURCE_DIR}/src/server/room/RoomPackets.cpp
    ${PROJECT_SOURCE_DIR}/src/server/room/HandleClients.cpp
    ${PROJECT_SOURCE_DIR}/src/server/smash/SmashServer.cpp
    ${PROJECT_SOURCE_DIR}/src/server/smash/HandlePackets.cpp
    ${PROJECT_SOURCE_DIR}/src/server/smash/SendPackets.cpp
    ${PROJECT_SOURCE_DIR}/src/server/smash/HandlePlayers.cpp
    ${PROJECT_SOURCE_DIR}/src/server/smash/HandleWorld.cpp
    ${PROJECT_SOURCE_DIR}/src/server/smash/HandleAttack.cpp
    ${PROJECT_SOURCE_DIR}/src/server/smash/HandleSpecialAttack.cpp
    ${PROJECT_SOURCE_DIR}/src/engine/ecs/systems.cpp
)

add_executable(${TARGET_SERVER} ${SRC_SERVER})

# Binary at the root of the repository
set_target_properties(${TARGET_SERVER}
    PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "$<1:${PROJECT_SOURCE_DIR}>"
)

target_include_directories(${TARGET_SERVER} PRIVATE ${PROJECT_SOURCE_DIR}/include)

# The network goes through engine_network: no direct Asio here
target_link_libraries(${TARGET_SERVER} PRIVATE
    smash_protocol
    engine_ecs
    engine_network
    Threads::Threads
)