#pragma once

#include <bento/wire_size.hpp>
#include <bento/detail/fixed_size.hpp>
#include <bento/detail/reflection.hpp>
#include <bento/detail/swap_bytes.hpp>
#include <bento/detail/traits.hpp>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <meta>
#include <tuple>
#include <type_traits>

namespace bento::detail {

template<typename T>
consteval bool can_read_unchecked() {
    if constexpr (detail::has_recipe_v<T>) {
        return false;
    } else if constexpr (std::is_arithmetic_v<T> || std::is_enum_v<T>) {
        return true;
    } else if constexpr (!detail::is_fixed_size<T>()) {
        return false;
    } else if constexpr (detail::is_std_array_v<T>) {
        return detail::can_read_unchecked<typename T::value_type>();
    } else if constexpr (detail::is_std_pair_v<T>) {
        if constexpr (std::is_const_v<typename T::first_type>) {
            return false;
        } else {
            return detail::can_read_unchecked<typename T::first_type>() &&
                   detail::can_read_unchecked<typename T::second_type>();
        }
    } else {
        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using FieldType = [:std::meta::type_of(field):];

            if (!detail::can_read_unchecked<FieldType>()) {
                return false;
            }
        }

        return true;
    }
}

template<std::endian ByteOrder, typename T>
void read_unchecked(const std::byte* input, T& value) {
    if constexpr (std::is_arithmetic_v<T>) {
        std::memcpy(&value, input, sizeof(T));

        if constexpr (ByteOrder != std::endian::native) {
            value = detail::swap_bytes(value);
        }
    } else if constexpr (std::is_enum_v<T>) {
        detail::enum_integer_t<T> number;
        detail::read_unchecked<ByteOrder>(input, number);
        value = static_cast<T>(number);
    } else if constexpr (detail::is_std_array_v<T>) {
        for (auto& element : value) {
            detail::read_unchecked<ByteOrder>(input, element);
            input += bento::wire_size<typename T::value_type>();
        }
    } else if constexpr (detail::is_std_pair_v<T>) {
        detail::read_unchecked<ByteOrder>(input, value.first);
        detail::read_unchecked<ByteOrder>(input + bento::wire_size<typename T::first_type>(),
                                          value.second);
    } else {
        constexpr std::endian struct_byte_order = detail::byte_order_of<T>(ByteOrder);

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using FieldType = [:std::meta::type_of(field):];

            detail::read_unchecked<struct_byte_order>(input, value.[:field:]);
            input += bento::wire_size<FieldType>() + detail::padding_size_of(field);
        }
    }
}

template<std::endian ByteOrder, typename T>
bool has_valid_bytes(const std::byte* input) {
    if constexpr (std::is_same_v<T, bool>) {
        return std::to_integer<std::uint8_t>(*input) <= 1;
    } else if constexpr (std::is_arithmetic_v<T>) {
        return true;
    } else if constexpr (std::is_enum_v<T>) {
        if constexpr (detail::enumerators<T>().empty()) {
            return true;
        } else {
            using IntegerType = detail::enum_integer_t<T>;

            IntegerType number;
            detail::read_unchecked<ByteOrder>(input, number);

            template for (constexpr std::meta::info enumerator : detail::enumerators<T>()) {
                if (number == static_cast<IntegerType>([:enumerator:])) {
                    return true;
                }
            }

            return false;
        }
    } else if constexpr (detail::is_std_array_v<T>) {
        for (std::size_t i = 0; i < std::tuple_size_v<T>; ++i) {
            if (!detail::has_valid_bytes<ByteOrder, typename T::value_type>(input)) {
                return false;
            }

            input += bento::wire_size<typename T::value_type>();
        }

        return true;
    } else if constexpr (detail::is_std_pair_v<T>) {
        using FirstType = typename T::first_type;
        using SecondType = typename T::second_type;

        return detail::has_valid_bytes<ByteOrder, FirstType>(input) &&
               detail::has_valid_bytes<ByteOrder, SecondType>(input +
                                                              bento::wire_size<FirstType>());
    } else {
        constexpr std::endian struct_byte_order = detail::byte_order_of<T>(ByteOrder);

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using FieldType = [:std::meta::type_of(field):];

            if (!detail::has_valid_bytes<struct_byte_order, FieldType>(input)) {
                return false;
            }

            input += bento::wire_size<FieldType>() + detail::padding_size_of(field);
        }

        return true;
    }
}

}
