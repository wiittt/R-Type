# One executable per tests/test_*.cpp, registered in CTest.
#   cmake -B build -DBUILD_TESTS=ON && cmake --build build && ctest --test-dir build --output-on-failure
# A test that needs more than the engine and the game layer must link it here.
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/tests/test_*.cpp)

foreach(test_src IN LISTS TEST_SOURCES)
    get_filename_component(test_name ${test_src} NAME_WE)
    add_executable(${test_name} ${test_src})
    target_link_libraries(${test_name} PRIVATE smash_game engine_core)
    if(SANITIZERS)
        target_compile_options(${test_name} PRIVATE -fsanitize=address,undefined -g)
        target_link_options(${test_name} PRIVATE -fsanitize=address,undefined)
    endif()
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
