cmake_minimum_required(VERSION 3.25)
project(bento LANGUAGES CXX)

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_VERSION VERSION_LESS 16)
    message(FATAL_ERROR "bento needs GCC 16 or newer, but CMake found "
            "${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
endif()

add_library(bento INTERFACE)
target_include_directories(bento INTERFACE include)
target_compile_options(bento INTERFACE -std=c++26 -freflection)

enable_testing()
add_executable(bento_test tests/bento_test.cpp)
target_link_libraries(bento_test PRIVATE bento)
target_compile_options(bento_test PRIVATE -Wall -Wextra)
add_test(NAME bento_test COMMAND bento_test)