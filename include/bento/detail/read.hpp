#pragma once

#include <bento/types.hpp>
#include <bento/wire_size.hpp>
#include <bento/detail/defaults.hpp>
#include <bento/detail/read_unchecked.hpp>
#include <bento/detail/reflection.hpp>
#include <bento/detail/size_checks.hpp>
#include <bento/detail/traits.hpp>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <expected>
#include <meta>
#include <ranges>
#include <span>
#include <type_traits>
#include <utility>
#include <variant>

namespace bento::detail {

template<std::endian ByteOrder, typename T>
std::expected<T, error> read(std::span<const std::byte>& input);

template<std::endian ByteOrder, typename LengthType, typename Element>
std::expected<std::size_t, error> read_length(std::span<const std::byte>& input) {
    auto length = detail::read<ByteOrder, LengthType>(input);
    if (!length) {
        return std::unexpected(length.error());
    }

    constexpr std::size_t width = detail::minimum_element_size<Element>();
    if constexpr (width != 0) {
        // Check before narrowing or multiplying the untrusted count.
        if (*length > input.size() / width) {
            return std::unexpected(error::input_too_small);
        }
    }

    if (!detail::has_valid_element_count<Element>(*length)) {
        return std::unexpected(error::length_too_large);
    }

    return static_cast<std::size_t>(*length);
}

template<typename T>
consteval bool can_read_in_place() {
    return std::is_default_constructible_v<T> && std::is_move_assignable_v<T>;
}

template<std::endian ByteOrder, typename LengthType = detail::default_length_type, typename T>
std::expected<void, error> read_to(std::span<const std::byte>& input, T& value);

template<typename Range>
void reserve_elements(Range& elements, std::size_t length, std::size_t input_size) {
    if constexpr (requires { elements.reserve(length); }) {
        std::size_t max_length = input_size / sizeof(typename Range::value_type);

        elements.reserve(std::min(length, max_length));
    }
}

template<std::endian ByteOrder, typename Range>
std::expected<void, error> append_element(std::span<const std::byte>& input, Range& elements) {
    using ElementType = typename Range::value_type;

    if constexpr (detail::is_map_v<Range>) {
        using KeyType = typename Range::key_type;
        using MappedType = typename Range::mapped_type;

        std::expected<KeyType, error> key = detail::read<ByteOrder, KeyType>(input);
        if (!key) {
            return std::unexpected(key.error());
        }

        std::expected<MappedType, error> mapped_value = detail::read<ByteOrder, MappedType>(input);
        if (!mapped_value) {
            return std::unexpected(mapped_value.error());
        }

        elements.insert_or_assign(elements.end(), std::move(*key), std::move(*mapped_value));

        return {};
    } else if constexpr (std::ranges::contiguous_range<Range> &&
                         detail::can_read_in_place<ElementType>()) {
        return detail::read_to<ByteOrder>(input, elements.emplace_back());
    } else {
        std::expected<ElementType, error> element = detail::read<ByteOrder, ElementType>(input);
        if (!element) {
            return std::unexpected(element.error());
        }

        elements.insert(elements.end(), std::move(*element));

        return {};
    }
}

template<std::endian ByteOrder, typename Range>
std::expected<void, error> read_elements(std::span<const std::byte>& input, Range& elements,
                                         std::size_t length) {
    using ElementType = typename Range::value_type;

    if constexpr (detail::is_string_v<Range>) {
        elements.assign(reinterpret_cast<const char*>(input.data()), length);
        input = input.subspan(length);
    } else if constexpr (std::ranges::contiguous_range<Range> &&
                         detail::can_prevalidate<ElementType>()) {
        constexpr std::size_t element_size = bento::wire_size<ElementType>();
        std::size_t size = length * element_size;

        elements.resize(length);

        if constexpr (detail::can_copy_wire_bytes<ElementType, ByteOrder>()) {
            std::ranges::copy(input.first(size),
                              std::as_writable_bytes(std::span(elements)).data());
            input = input.subspan(size);
        } else {
            for (ElementType& element : elements) {
                if (!detail::validate_bytes<ByteOrder, ElementType>(input.data())) {
                    return std::unexpected(error::invalid_value);
                }

                detail::read_unchecked<ByteOrder>(input.data(), element);
                input = input.subspan(element_size);
            }
        }
    } else {
        elements.clear();
        detail::reserve_elements(elements, length, input.size());

        for (std::size_t i = 0; i < length; ++i) {
            std::expected<void, error> result = detail::append_element<ByteOrder>(input, elements);
            if (!result) {
                return result;
            }
        }
    }

    return {};
}

template<std::endian ByteOrder, typename LengthType, typename T>
std::expected<void, error> read_to(std::span<const std::byte>& input, T& value) {
    if constexpr (detail::can_prevalidate<T>()) {
        constexpr std::size_t size = bento::wire_size<T>();

        if (input.size() < size) {
            return std::unexpected(error::input_too_small);
        }

        if (!detail::validate_bytes<ByteOrder, T>(input.data())) {
            return std::unexpected(error::invalid_value);
        }

        detail::read_unchecked<ByteOrder>(input.data(), value);
        input = input.subspan(size);

        return {};
    } else if constexpr (detail::has_recipe_v<T>) {
        std::expected<T, error> result = detail::read<ByteOrder, T>(input);
        if (!result) {
            return std::unexpected(result.error());
        }

        value = std::move(*result);

        return {};
    } else if constexpr (detail::is_length_prefixed_v<T>) {
        auto length = detail::read_length<ByteOrder, LengthType, typename T::value_type>(input);
        if (!length) {
            return std::unexpected(length.error());
        }

        return detail::read_elements<ByteOrder>(input, value, *length);
    } else if constexpr (detail::is_array_v<T>) {
        for (auto& element : value) {
            std::expected<void, error> result = detail::read_to<ByteOrder>(input, element);
            if (!result) {
                return result;
            }
        }

        return {};
    } else if constexpr (detail::is_pair_v<T>) {
        std::expected<void, error> result = detail::read_to<ByteOrder>(input, value.first);
        if (!result) {
            return result;
        }

        return detail::read_to<ByteOrder>(input, value.second);
    } else if constexpr (detail::is_variant_v<T>) {
        using IdType = decltype(detail::id_of<T, 0>());

        std::expected<IdType, error> message_id = detail::read<ByteOrder, IdType>(input);
        if (!message_id) {
            return std::unexpected(message_id.error());
        }

        template for (constexpr std::size_t index : detail::variant_indices<T>()) {
            if (*message_id == detail::id_of<T, index>()) {
                using MessageType = std::variant_alternative_t<index, T>;

                if constexpr (detail::can_read_in_place<MessageType>()) {
                    return detail::read_to<ByteOrder>(input, value.template emplace<index>());
                } else {
                    std::expected<MessageType, error> message =
                        detail::read<ByteOrder, MessageType>(input);
                    if (!message) {
                        return std::unexpected(message.error());
                    }

                    value.template emplace<index>(std::move(*message));

                    return {};
                }
            }
        }

        return std::unexpected(error::invalid_value);
    } else {
        constexpr std::endian struct_byte_order = detail::byte_order_of<T>(ByteOrder);

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using FieldLengthType = [:detail::length_type_of<field>():];

            std::expected<void, error> result =
                detail::read_to<struct_byte_order, FieldLengthType>(input, value.[:field:]);
            if (!result) {
                return result;
            }

            std::size_t padding_size = detail::padding_size_of(field);
            if (input.size() < padding_size) {
                return std::unexpected(error::input_too_small);
            }

            input = input.subspan(padding_size);
        }

        return {};
    }
}

template<std::endian ByteOrder, typename T>
std::expected<T, error> read(std::span<const std::byte>& input) {
    if constexpr (detail::has_recipe_v<T>) {
        using DataType = detail::recipe_data_t<T>;

        std::expected<DataType, error> data = detail::read<ByteOrder, DataType>(input);
        if (!data) {
            return std::unexpected(data.error());
        }

        return recipe<T>::from_data(*data);
    } else if constexpr (detail::is_pair_v<T> && !detail::can_read_in_place<T>()) {
        using FirstType = std::remove_const_t<typename T::first_type>;
        using SecondType = typename T::second_type;

        std::expected<FirstType, error> first = detail::read<ByteOrder, FirstType>(input);
        if (!first) {
            return std::unexpected(first.error());
        }

        std::expected<SecondType, error> second = detail::read<ByteOrder, SecondType>(input);
        if (!second) {
            return std::unexpected(second.error());
        }

        return T{std::move(*first), std::move(*second)};
    } else {
        static_assert(std::is_default_constructible_v<T>,
                      "bento: " + detail::type_name<T>() + " needs a default constructor");

        std::expected<T, error> value;

        std::expected<void, error> result = detail::read_to<ByteOrder>(input, *value);
        if (!result) {
            return std::unexpected(result.error());
        }

        return value;
    }
}

}
