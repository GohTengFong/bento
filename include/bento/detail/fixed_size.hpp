#pragma once

#include <bento/detail/reflection.hpp>
#include <bento/detail/traits.hpp>

#include <meta>
#include <tuple>
#include <type_traits>

namespace bento::detail {

template<typename T>
consteval bool has_fixed_wire_size() {
    if constexpr (detail::has_recipe_v<T>) {
        return detail::has_fixed_wire_size<detail::recipe_data_t<T>>();
    } else if constexpr (std::is_arithmetic_v<T> || std::is_enum_v<T>) {
        return true;
    } else if constexpr (detail::is_length_prefixed_v<T> || detail::is_variant_v<T>) {
        return false;
    } else if constexpr (detail::is_array_v<T>) {
        return std::tuple_size_v<T> == 0 || detail::has_fixed_wire_size<typename T::value_type>();
    } else if constexpr (detail::is_pair_v<T>) {
        return detail::has_fixed_wire_size<std::remove_const_t<typename T::first_type>>() &&
               detail::has_fixed_wire_size<typename T::second_type>();
    } else {
        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using FieldType = [:std::meta::type_of(field):];

            if (!detail::has_fixed_wire_size<FieldType>()) {
                return false;
            }
        }

        return true;
    }
}

}
