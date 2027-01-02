#pragma once

#include <bento/types.hpp>
#include <bento/detail/defaults.hpp>
#include <bento/detail/fixed_size.hpp>
#include <bento/detail/reflection.hpp>
#include <bento/detail/swap_bytes.hpp>
#include <bento/detail/traits.hpp>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstring>
#include <meta>
#include <type_traits>
#include <utility>
#include <variant>

namespace bento::detail {

template<typename LengthType = detail::default_length_type, typename T>
bool lengths_fit(const T& value) {
    if constexpr (detail::has_recipe_v<T>) {
        return detail::lengths_fit(recipe<T>::to_data(value));
    } else if constexpr (detail::is_fixed_size<T>()) {
        return true;
    } else if constexpr (detail::is_std_string_v<T>) {
        return std::in_range<LengthType>(value.size());
    } else if constexpr (detail::has_length_v<T>) {
        if (!std::in_range<LengthType>(value.size())) {
            return false;
        }

        for (const auto& element : value) {
            if (!detail::lengths_fit(element)) {
                return false;
            }
        }

        return true;
    } else if constexpr (detail::is_std_array_v<T>) {
        for (const auto& element : value) {
            if (!detail::lengths_fit(element)) {
                return false;
            }
        }

        return true;
    } else if constexpr (detail::is_std_pair_v<T>) {
        return detail::lengths_fit(value.first) && detail::lengths_fit(value.second);
    } else if constexpr (detail::is_std_variant_v<T>) {
        return std::visit([](const auto& message) { return detail::lengths_fit(message); }, value);
    } else {
        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using FieldLengthType = [:detail::length_type_of<field>():];

            if (!detail::lengths_fit<FieldLengthType>(value.[:field:])) {
                return false;
            }
        }

        return true;
    }
}

template<std::endian ByteOrder, typename LengthType = detail::default_length_type, typename T>
std::byte* write(const T& value, std::byte* output) {
    if constexpr (detail::has_recipe_v<T>) {
        return detail::write<ByteOrder>(recipe<T>::to_data(value), output);
    } else if constexpr (std::is_arithmetic_v<T>) {
        T number = value;

        if constexpr (ByteOrder != std::endian::native) {
            number = detail::swap_bytes(number);
        }

        std::memcpy(output, &number, sizeof(T));

        return output + sizeof(T);
    } else if constexpr (std::is_enum_v<T>) {
        return detail::write<ByteOrder>(static_cast<detail::enum_integer_t<T>>(value), output);
    } else if constexpr (detail::has_length_v<T>) {
        output = detail::write<ByteOrder>(static_cast<LengthType>(value.size()), output);

        for (const auto& element : value) {
            output = detail::write<ByteOrder>(element, output);
        }

        return output;
    } else if constexpr (detail::is_std_array_v<T>) {
        for (const auto& element : value) {
            output = detail::write<ByteOrder>(element, output);
        }

        return output;
    } else if constexpr (detail::is_std_pair_v<T>) {
        output = detail::write<ByteOrder>(value.first, output);
        output = detail::write<ByteOrder>(value.second, output);

        return output;
    } else if constexpr (detail::is_std_variant_v<T>) {
        template for (constexpr std::size_t index : detail::variant_indexes<T>()) {
            if (value.index() == index) {
                output = detail::write<ByteOrder>(detail::id_of<T, index>(), output);
                output = detail::write<ByteOrder>(std::get<index>(value), output);
            }
        }

        return output;
    } else {
        constexpr std::endian struct_byte_order = detail::byte_order_of<T>(ByteOrder);

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using FieldLengthType = [:detail::length_type_of<field>():];

            output = detail::write<struct_byte_order, FieldLengthType>(value.[:field:], output);
            output = std::fill_n(output, detail::padding_size_of(field), std::byte{0});
        }

        return output;
    }
}

}
