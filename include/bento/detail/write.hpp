#pragma once

#include <bento/types.hpp>
#include <bento/wire_size.hpp>
#include <bento/detail/defaults.hpp>
#include <bento/detail/fixed_size.hpp>
#include <bento/detail/reflection.hpp>
#include <bento/detail/size_checks.hpp>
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
bool has_valid_lengths(const T& value) {
    if constexpr (detail::has_recipe_v<T>) {
        return detail::has_valid_lengths(recipe<T>::to_data(value));
    } else if constexpr (detail::has_fixed_wire_size<T>()) {
        return true;
    } else if constexpr (detail::is_length_prefixed_v<T>) {
        using Element = std::ranges::range_value_t<T>;
        if (!std::in_range<LengthType>(value.size()) ||
            !detail::has_valid_element_count<Element>(value.size())) {
            return false;
        }

        if constexpr (!detail::has_fixed_wire_size<Element>()) {
            for (const auto& element : value) {
                if (!detail::has_valid_lengths(element)) {
                    return false;
                }
            }
        }

        return true;
    } else if constexpr (detail::is_array_v<T>) {
        for (const auto& element : value) {
            if (!detail::has_valid_lengths(element)) {
                return false;
            }
        }

        return true;
    } else if constexpr (detail::is_pair_v<T>) {
        return detail::has_valid_lengths(value.first) && detail::has_valid_lengths(value.second);
    } else if constexpr (detail::is_variant_v<T>) {
        return std::visit(
            [](const auto& message) { return detail::has_valid_lengths(message); }, value);
    } else {
        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using FieldLengthType = [:detail::length_type_of<field>():];

            if (!detail::has_valid_lengths<FieldLengthType>(value.[:field:])) {
                return false;
            }
        }

        return true;
    }
}

template<std::endian ByteOrder, typename LengthType = detail::default_length_type, typename T>
std::byte* write_to(const T& value, std::byte* output);

template<std::endian ByteOrder, typename Range>
std::byte* write_elements(const Range& elements, std::byte* output) {
    using ElementType = std::ranges::range_value_t<Range>;

    if constexpr (std::ranges::contiguous_range<Range> &&
                  detail::can_copy_wire_bytes<ElementType, ByteOrder>()) {
        return std::ranges::copy(std::as_bytes(std::span(elements)), output).out;
    } else {
        for (const auto& element : elements) {
            output = detail::write_to<ByteOrder>(element, output);
        }

        return output;
    }
}

template<std::endian ByteOrder, typename LengthType, typename T>
std::byte* write_to(const T& value, std::byte* output) {
    if constexpr (detail::has_recipe_v<T>) {
        return detail::write_to<ByteOrder>(recipe<T>::to_data(value), output);
    } else if constexpr (std::is_arithmetic_v<T>) {
        T number = value;

        if constexpr (!detail::is_native_byte_order_v<ByteOrder>) {
            number = detail::swap_bytes(number);
        }

        std::memcpy(output, &number, sizeof(T));

        return output + sizeof(T);
    } else if constexpr (std::is_enum_v<T>) {
        return detail::write_to<ByteOrder>(static_cast<detail::enum_wire_type_t<T>>(value), output);
    } else if constexpr (detail::is_length_prefixed_v<T>) {
        output = detail::write_to<ByteOrder>(static_cast<LengthType>(value.size()), output);

        return detail::write_elements<ByteOrder>(value, output);
    } else if constexpr (detail::is_array_v<T>) {
        return detail::write_elements<ByteOrder>(value, output);
    } else if constexpr (detail::is_pair_v<T>) {
        output = detail::write_to<ByteOrder>(value.first, output);
        output = detail::write_to<ByteOrder>(value.second, output);

        return output;
    } else if constexpr (detail::is_variant_v<T>) {
        template for (constexpr std::size_t index : detail::variant_indices<T>()) {
            if (value.index() == index) {
                output = detail::write_to<ByteOrder>(detail::id_of<T, index>(), output);
                output = detail::write_to<ByteOrder>(std::get<index>(value), output);
            }
        }

        return output;
    } else {
        constexpr std::endian struct_byte_order = detail::byte_order_of<T>(ByteOrder);

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using FieldLengthType = [:detail::length_type_of<field>():];

            output = detail::write_to<struct_byte_order, FieldLengthType>(value.[:field:], output);
            output = std::fill_n(output, detail::padding_size_of(field), std::byte{0});
        }

        return output;
    }
}

}
