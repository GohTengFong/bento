#pragma once

#include <bento/types.hpp>
#include <bento/detail/defaults.hpp>
#include <bento/detail/traits.hpp>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <meta>
#include <span>
#include <type_traits>
#include <vector>

namespace bento::detail {

consteval bool has_no_byte_order(std::meta::info field) {
    return std::meta::annotations_of_with_type(field, ^^byte_order).empty();
}

consteval bool has_no_repeated_annotation(std::meta::info item) {
    return std::meta::annotations_of_with_type(item, ^^byte_order).size() <= 1 &&
           std::meta::annotations_of_with_type(item, ^^length_prefix).size() <= 1 &&
           std::meta::annotations_of_with_type(item, ^^padding).size() <= 1;
}

template<typename T>
consteval std::span<const std::meta::info> fields() {
    static_assert(std::is_class_v<T> && std::is_aggregate_v<T>,
                  "bento: unsupported type, write a bento::recipe<T> for it");
    static_assert(std::meta::bases_of(^^T, std::meta::access_context::unchecked()).empty(),
                  "bento: structs with a base class are not supported");
    static_assert(std::meta::annotations_of_with_type(^^T, ^^length_prefix).empty(),
                  "bento: length<> goes on a field, not on a struct");
    static_assert(std::meta::annotations_of_with_type(^^T, ^^padding).empty(),
                  "bento: padding_after<> goes on a field, not on a struct");

    constexpr std::span<const std::meta::info> members = std::define_static_array(
        std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::current()));

    static_assert(std::ranges::all_of(members, detail::has_no_byte_order),
                  "bento: byte order goes on a struct, not on a field");
    static_assert(detail::has_no_repeated_annotation(^^T) &&
                      std::ranges::all_of(members, detail::has_no_repeated_annotation),
                  "bento: the same kind of annotation is used twice");

    return members;
}

template<typename T>
consteval std::span<const std::meta::info> enumerators() {
    return std::define_static_array(std::meta::enumerators_of(^^T));
}

template<typename T>
consteval std::endian byte_order_of(std::endian parent_byte_order) {
    std::vector<std::meta::info> annotations =
        std::meta::annotations_of_with_type(^^T, ^^byte_order);

    if (annotations.empty()) {
        return parent_byte_order;
    }

    return std::meta::extract<byte_order>(annotations[0]).value;
}

template<std::meta::info Field>
consteval std::meta::info length_type_of() {
    using FieldType = [:std::meta::type_of(Field):];

    static_assert(detail::has_length_v<FieldType> ||
                      std::meta::annotations_of_with_type(Field, ^^length_prefix).empty(),
                  "bento: length<> only works on strings, vectors, sets and maps");

    std::vector<std::meta::info> annotations =
        std::meta::annotations_of_with_type(Field, ^^length_prefix);

    if (annotations.empty()) {
        return ^^detail::default_length_type;
    }

    return std::meta::extract<length_prefix>(annotations[0]).type;
}

consteval std::size_t padding_size_of(std::meta::info field) {
    std::vector<std::meta::info> annotations =
        std::meta::annotations_of_with_type(field, ^^padding);

    if (annotations.empty()) {
        return 0;
    }

    return std::meta::extract<padding>(annotations[0]).size;
}

}
