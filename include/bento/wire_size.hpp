#pragma once

#include <bento/types.hpp>
#include <bento/detail/defaults.hpp>
#include <bento/detail/fixed_size.hpp>
#include <bento/detail/reflection.hpp>
#include <bento/detail/size_checks.hpp>
#include <bento/detail/traits.hpp>

#include <cstddef>
#include <meta>
#include <ranges>
#include <tuple>
#include <type_traits>
#include <variant>

namespace bento {

template<typename T>
consteval std::size_t wire_size() {
    static_assert(detail::has_fixed_wire_size<T>(),
                  "bento: this type has no fixed size, use wire_size(value) instead");

    if constexpr (detail::has_recipe_v<T>) {
        return bento::wire_size<detail::recipe_data_t<T>>();
    } else if constexpr (std::is_arithmetic_v<T>) {
        return sizeof(T);
    } else if constexpr (std::is_enum_v<T>) {
        return sizeof(detail::enum_wire_type_t<T>);
    } else if constexpr (detail::is_array_v<T>) {
        if constexpr (std::tuple_size_v<T> == 0) {
            return 0;
        } else {
            return detail::multiply_size(std::tuple_size_v<T>,
                                         bento::wire_size<typename T::value_type>());
        }
    } else if constexpr (detail::is_pair_v<T>) {
        return detail::add_size(bento::wire_size<std::remove_const_t<typename T::first_type>>(),
                                bento::wire_size<typename T::second_type>());
    } else {
        std::size_t size = 0;

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using FieldType = [:std::meta::type_of(field):];

            size = detail::add_size(size, bento::wire_size<FieldType>());
            size = detail::add_size(size, detail::padding_size_of(field));
        }

        return size;
    }
}

template<typename LengthType = detail::default_length_type, typename T>
std::size_t wire_size(const T& value) {
    if constexpr (detail::has_recipe_v<T>) {
        return bento::wire_size(recipe<T>::to_data(value));
    } else if constexpr (detail::has_fixed_wire_size<T>()) {
        return bento::wire_size<T>();
    } else if constexpr (detail::is_string_v<T>) {
        return detail::add_size(sizeof(LengthType), value.size());
    } else if constexpr (detail::is_array_v<T>) {
        std::size_t size = 0;

        for (const auto& element : value) {
            size = detail::add_size(size, bento::wire_size(element));
        }

        return size;
    } else if constexpr (detail::is_length_prefixed_v<T>) {
        using ElementType = std::ranges::range_value_t<T>;

        if constexpr (detail::has_fixed_wire_size<ElementType>()) {
            auto bytes = detail::multiply_size(value.size(), bento::wire_size<ElementType>());
            return detail::add_size(sizeof(LengthType), bytes);
        } else {
            std::size_t size = sizeof(LengthType);

            for (const auto& element : value) {
                size = detail::add_size(size, bento::wire_size(element));
            }

            return size;
        }
    } else if constexpr (detail::is_pair_v<T>) {
        return detail::add_size(bento::wire_size(value.first), bento::wire_size(value.second));
    } else if constexpr (detail::is_variant_v<T>) {
        std::size_t message_size =
            std::visit([](const auto& message) { return bento::wire_size(message); }, value);

        return detail::add_size(sizeof(detail::id_of<T, 0>()), message_size);
    } else {
        std::size_t size = 0;

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using FieldLengthType = [:detail::length_type_of<field>():];

            size = detail::add_size(size, bento::wire_size<FieldLengthType>(value.[:field:]));
            size = detail::add_size(size, detail::padding_size_of(field));
        }

        return size;
    }
}

}
