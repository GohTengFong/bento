cmake_minimum_required(VERSION 3.25)
project(bento LANGUAGES CXX)

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_VERSION VERSION_LESS 16)
    message(FATAL_ERROR "bento needs GCC 16 or newer, but CMake found "
            "${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
endif()

add_library(bento INTERFACE)
add_library(bento::bento ALIAS bento)
target_include_directories(bento INTERFACE include)
target_compile_options(bento INTERFACE -std=c++26 -freflection)

option(BENTO_BUILD_TESTS "Build Bento tests" ${PROJECT_IS_TOP_LEVEL})
if(BENTO_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
