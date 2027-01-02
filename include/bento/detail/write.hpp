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
#include <ranges>
#include <span>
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

        if constexpr (!detail::is_fixed_size<std::ranges::range_value_t<T>>()) {
            for (const auto& element : value) {
                if (!detail::lengths_fit(element)) {
                    return false;
                }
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
std::byte* write(const T& value, std::byte* output);

template<std::endian ByteOrder, typename Range>
std::byte* write_elements(const Range& elements, std::byte* output) {
    using ElementType = std::ranges::range_value_t<Range>;

    if constexpr (std::ranges::contiguous_range<Range> &&
                  detail::can_copy_bytes<ElementType, ByteOrder>()) {
        return std::ranges::copy(std::as_bytes(std::span(elements)), output).out;
    } else {
        for (const auto& element : elements) {
            output = detail::write<ByteOrder>(element, output);
        }

        return output;
    }
}

template<std::endian ByteOrder, typename LengthType, typename T>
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

        return detail::write_elements<ByteOrder>(value, output);
    } else if constexpr (detail::is_std_array_v<T>) {
        return detail::write_elements<ByteOrder>(value, output);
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
