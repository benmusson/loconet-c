cmake_minimum_required(VERSION 3.16)

if(ESP_PLATFORM)
    idf_component_register(SRCS "src/loconet.c" INCLUDE_DIRS "src")
    return()
endif()

project(loconet VERSION 0.2.0 LANGUAGES C)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(LOCONET_TOP_LEVEL ON)
else()
    set(LOCONET_TOP_LEVEL OFF)
endif()

option(LOCONET_BUILD_TESTS "Build the host unit tests" ${LOCONET_TOP_LEVEL})
option(LOCONET_STRICT "Treat warnings as errors" ${LOCONET_TOP_LEVEL})
option(LOCONET_BUILD_EXAMPLES "Build the examples" ${LOCONET_TOP_LEVEL})
option(LOCONET_SANITIZE "Build with address and undefined behaviour sanitizers" OFF)

add_library(loconet src/loconet.c)
target_include_directories(loconet PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
set_target_properties(loconet PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)

function(loconet_apply_build_flags target)
    if(LOCONET_STRICT)
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    if(LOCONET_SANITIZE)
        target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
        target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    endif()
endfunction()

loconet_apply_build_flags(loconet)

if(LOCONET_BUILD_TESTS OR LOCONET_BUILD_EXAMPLES)
    enable_testing()
endif()

if(LOCONET_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(LOCONET_BUILD_TESTS)
    add_executable(loconet_tests
        test/main.c
        test/test.c
        test/fixtures.c
        test/test_version.c
        test/test_message.c
        test/test_framer.c
        test/test_opcode.c
        test/test_codec.c
        test/test_loco_slot.c
        test/test_special_slots.c
        test/test_bus.c
        test/test_loconet.c
        test/fake_port.c
    )
    target_link_libraries(loconet_tests PRIVATE loconet)
    set_target_properties(loconet_tests PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    loconet_apply_build_flags(loconet_tests)
    add_test(NAME loconet_tests COMMAND loconet_tests)
endif()
