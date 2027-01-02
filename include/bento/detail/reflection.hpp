#pragma once

#include <bento/types.hpp>
#include <bento/detail/defaults.hpp>
#include <bento/detail/traits.hpp>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <meta>
#include <ranges>
#include <span>
#include <type_traits>
#include <variant>
#include <vector>

namespace bento::detail {

consteval bool is_id_annotation(std::meta::info annotation) {
    std::meta::info type = std::meta::remove_cv(std::meta::type_of(annotation));

    return std::meta::has_template_arguments(type) && std::meta::template_of(type) == ^^id;
}

consteval std::meta::info id_annotation_of(std::meta::info type) {
    for (std::meta::info annotation : std::meta::annotations_of(std::meta::dealias(type))) {
        if (detail::is_id_annotation(annotation)) {
            return std::meta::constant_of(annotation);
        }
    }

    return std::meta::info{};
}

consteval bool has_id(std::meta::info type) {
    return std::meta::is_class_type(type) &&
           detail::id_annotation_of(type) != std::meta::info{};
}

consteval bool has_no_id(std::meta::info field) {
    return std::ranges::none_of(std::meta::annotations_of(field), detail::is_id_annotation);
}

consteval bool has_no_byte_order(std::meta::info field) {
    return std::meta::annotations_of_with_type(field, ^^byte_order).empty();
}

consteval bool has_no_repeated_annotation(std::meta::info item) {
    return std::meta::annotations_of_with_type(item, ^^byte_order).size() <= 1 &&
           std::meta::annotations_of_with_type(item, ^^length).size() <= 1 &&
           std::meta::annotations_of_with_type(item, ^^padding).size() <= 1 &&
           std::ranges::count_if(std::meta::annotations_of(item), detail::is_id_annotation) <= 1;
}

template<typename T>
consteval std::span<const std::meta::info> fields() {
    static_assert(std::is_class_v<T> && std::is_aggregate_v<T>,
                  "bento: unsupported type, write a bento::recipe<T> for it");
    static_assert(std::meta::bases_of(^^T, std::meta::access_context::unchecked()).empty(),
                  "bento: structs with a base class are not supported");
    static_assert(std::meta::annotations_of_with_type(^^T, ^^length).empty(),
                  "bento: length_type<> goes on a field, not on a struct");
    static_assert(std::meta::annotations_of_with_type(^^T, ^^padding).empty(),
                  "bento: padding_after<> goes on a field, not on a struct");

    static constexpr std::span<const std::meta::info> members = std::define_static_array(
        std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::current()));

    static_assert(std::ranges::all_of(members, detail::has_no_byte_order),
                  "bento: byte order goes on a struct, not on a field");
    static_assert(std::ranges::all_of(members, detail::has_no_id),
                  "bento: id goes on a struct, not on a field");
    static_assert(detail::has_no_repeated_annotation(^^T) &&
                      std::ranges::all_of(members, detail::has_no_repeated_annotation),
                  "bento: the same kind of annotation is used twice");

    template for (constexpr std::meta::info field : members) {
        using FieldType = [:std::meta::type_of(field):];
        static_assert(detail::is_length_prefixed_v<FieldType> ||
                          std::meta::annotations_of_with_type(field, ^^length).empty(),
                      "bento: length_type<> only works on strings, vectors, sets and maps");
    }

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
    std::vector<std::meta::info> annotations =
        std::meta::annotations_of_with_type(Field, ^^length);

    if (annotations.empty()) {
        return ^^detail::default_length_type;
    }

    return std::meta::extract<length>(annotations[0]).type;
}

consteval std::size_t padding_size_of(std::meta::info field) {
    std::vector<std::meta::info> annotations =
        std::meta::annotations_of_with_type(field, ^^padding);

    if (annotations.empty()) {
        return 0;
    }

    return std::meta::extract<padding>(annotations[0]).size;
}

consteval bool has_uniform_id_type(std::span<const std::meta::info> types) {
    for (std::meta::info type : types) {
        if (std::meta::type_of(detail::id_annotation_of(type)) !=
            std::meta::type_of(detail::id_annotation_of(types[0]))) {
            return false;
        }
    }

    return true;
}

consteval bool has_unique_ids(std::span<const std::meta::info> types) {
    for (std::size_t i = 0; i < types.size(); ++i) {
        for (std::size_t j = i + 1; j < types.size(); ++j) {
            if (detail::id_annotation_of(types[i]) == detail::id_annotation_of(types[j])) {
                return false;
            }
        }
    }

    return true;
}

template<typename Variant>
consteval bool is_valid_variant() {
    constexpr std::span<const std::meta::info> types =
        std::define_static_array(std::meta::template_arguments_of(^^Variant));

    static_assert(std::ranges::all_of(types, detail::has_id) ||
                      std::ranges::none_of(types, detail::has_id),
                  "bento: give every type in a variant an id, or none of them");

    if constexpr (std::ranges::none_of(types, detail::has_id)) {
        static_assert(types.size() <= 256,
                      "bento: variants with more than 256 alternatives need explicit IDs");
    } else if constexpr (std::ranges::all_of(types, detail::has_id)) {
        static_assert(detail::has_uniform_id_type(types),
                      "bento: ids in a variant must have the same type");
        static_assert(detail::has_unique_ids(types),
                      "bento: two types in a variant have the same id");
    }

    return true;
}

template<typename Variant, std::size_t Index>
consteval auto id_of() {
    static_assert(detail::is_valid_variant<Variant>());

    using MessageType = std::variant_alternative_t<Index, Variant>;

    if constexpr (detail::has_id(^^MessageType)) {
        return [:detail::id_annotation_of(^^MessageType):].value;
    } else {
        return static_cast<std::uint8_t>(Index);
    }
}

template<typename Variant>
consteval std::span<const std::size_t> variant_indices() {
    return std::define_static_array(
        std::views::iota(std::size_t{0}, std::variant_size_v<Variant>));
}

}
