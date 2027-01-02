#pragma once

#include <bento/detail/reflection.hpp>
#include <bento/detail/traits.hpp>

#include <meta>
#include <type_traits>

namespace bento::detail {

template<typename T>
consteval bool is_fixed_size() {
    if constexpr (detail::has_recipe_v<T>) {
        static_assert(detail::is_valid_recipe<T>());

        return detail::is_fixed_size<detail::recipe_data_t<T>>();
    } else if constexpr (std::is_arithmetic_v<T> || std::is_enum_v<T>) {
        return true;
    } else if constexpr (detail::has_length_v<T> || detail::is_std_variant_v<T>) {
        return false;
    } else if constexpr (detail::is_std_array_v<T>) {
        return detail::is_fixed_size<typename T::value_type>();
    } else if constexpr (detail::is_std_pair_v<T>) {
        return detail::is_fixed_size<std::remove_const_t<typename T::first_type>>() &&
               detail::is_fixed_size<typename T::second_type>();
    } else {
        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using FieldType = [:std::meta::type_of(field):];

            if (!detail::is_fixed_size<FieldType>()) {
                return false;
            }
        }

        return true;
    }
}

}
