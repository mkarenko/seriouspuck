cmake_minimum_required(VERSION 3.16)
project(seriouspuck_core LANGUAGES CXX)

add_library(seriouspuck_core
    firmware/common/src/protocol.cpp
    firmware/rp2040/src/mapper.cpp)
target_include_directories(seriouspuck_core PUBLIC firmware/common/include firmware/rp2040/include)
target_compile_features(seriouspuck_core PUBLIC cxx_std_17)
target_compile_options(seriouspuck_core PRIVATE -Wall -Wextra -Wpedantic)

if(PROJECT_IS_TOP_LEVEL OR CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    option(SERIOUSPUCK_BUILD_TESTS "Build the host unit tests" ON)
else()
    option(SERIOUSPUCK_BUILD_TESTS "Build the host unit tests" OFF)
endif()

if(SERIOUSPUCK_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
