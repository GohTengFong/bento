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

foreach(name numbers structs enums arrays strings vectors pairs maps sets variants copying lengths padding recipe buffers)
    add_executable(${name}_test tests/${name}_test.cpp)
    target_link_libraries(${name}_test PRIVATE bento)
    target_compile_options(${name}_test PRIVATE -Wall -Wextra)
    add_test(NAME ${name} COMMAND ${name}_test)
endforeach()

function(add_compile_error_test name message)
    add_test(NAME ${name}
             COMMAND ${CMAKE_CXX_COMPILER} -std=c++26 -freflection -fsyntax-only
                     -I${CMAKE_CURRENT_SOURCE_DIR}/include
                     ${CMAKE_CURRENT_SOURCE_DIR}/tests/compile_errors/${name}.cpp)
    set_tests_properties(${name} PROPERTIES PASS_REGULAR_EXPRESSION "${message}")
endfunction()

add_compile_error_test(length_on_number "bento: length_type<> only works on")
add_compile_error_test(length_on_array "bento: length_type<> only works on")
add_compile_error_test(length_on_struct_field "bento: length_type<> only works on")
add_compile_error_test(length_on_struct "bento: length_type<> goes on a field")
add_compile_error_test(byte_order_on_number "bento: byte order goes on a struct")
add_compile_error_test(byte_order_on_struct_field "bento: byte order goes on a struct")
add_compile_error_test(padding_on_struct "bento: padding_after<> goes on a field")
add_compile_error_test(repeated_byte_order "bento: the same kind of annotation is used twice")
add_compile_error_test(repeated_length "bento: the same kind of annotation is used twice")
add_compile_error_test(repeated_padding "bento: the same kind of annotation is used twice")
add_compile_error_test(repeated_id "bento: the same kind of annotation is used twice")
add_compile_error_test(id_on_field "bento: id goes on a struct")
add_compile_error_test(variant_with_missing_id "bento: give every type in a variant an id")
add_compile_error_test(variant_with_repeated_id "bento: two types in a variant have the same id")
add_compile_error_test(variant_with_mixed_id_types "bento: ids in a variant must have the same type")
add_compile_error_test(no_default_constructor "bento: Booking needs a default constructor")
add_compile_error_test(pack_fixed_string "bento: this type has no fixed size")
