#pragma once

#include <bento/types.hpp>
#include <bento/detail/defaults.hpp>
#include <bento/detail/reflection.hpp>
#include <bento/detail/swap_bytes.hpp>
#include <bento/detail/traits.hpp>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <expected>
#include <meta>
#include <span>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

namespace bento::detail {

template<std::endian ByteOrder, typename T, typename LengthType = detail::default_length_type>
std::expected<T, error> read(std::span<const std::byte>& input);

template<std::endian ByteOrder, typename LengthType>
std::expected<LengthType, error> read_length(std::span<const std::byte>& input) {
    std::expected<LengthType, error> length = detail::read<ByteOrder, LengthType>(input);

    if (length && *length > input.size()) {
        return std::unexpected(error::input_too_small);
    }

    return length;
}

template<std::endian ByteOrder, typename T, typename LengthType>
std::expected<T, error> read(std::span<const std::byte>& input) {
    if constexpr (detail::has_recipe_v<T>) {
        static_assert(detail::is_valid_recipe<T>());

        using DataType = detail::recipe_data_t<T>;

        std::expected<DataType, error> data = detail::read<ByteOrder, DataType>(input);
        if (!data) {
            return std::unexpected(data.error());
        }

        return recipe<T>::from_data(*data);
    } else if constexpr (std::is_same_v<T, bool>) {
        std::expected<std::uint8_t, error> number = detail::read<ByteOrder, std::uint8_t>(input);
        if (!number) {
            return std::unexpected(number.error());
        }

        if (*number > 1) {
            return std::unexpected(error::invalid_value);
        }

        return *number == 1;
    } else if constexpr (std::is_arithmetic_v<T>) {
        if (input.size() < sizeof(T)) {
            return std::unexpected(error::input_too_small);
        }

        T number;
        std::memcpy(&number, input.data(), sizeof(T));
        input = input.subspan(sizeof(T));

        if constexpr (ByteOrder != std::endian::native) {
            number = detail::swap_bytes(number);
        }

        return number;
    } else if constexpr (std::is_enum_v<T>) {
        using IntegerType = detail::enum_integer_t<T>;

        std::expected<IntegerType, error> number = detail::read<ByteOrder, IntegerType>(input);
        if (!number) {
            return std::unexpected(number.error());
        }

        if constexpr (detail::enumerators<T>().empty()) {
            return static_cast<T>(*number);
        } else {
            template for (constexpr std::meta::info enumerator : detail::enumerators<T>()) {
                if (*number == static_cast<IntegerType>([:enumerator:])) {
                    return [:enumerator:];
                }
            }

            return std::unexpected(error::invalid_value);
        }
    } else if constexpr (detail::is_std_string_v<T>) {
        std::expected<LengthType, error> length = detail::read_length<ByteOrder, LengthType>(input);
        if (!length) {
            return std::unexpected(length.error());
        }

        std::string value(reinterpret_cast<const char*>(input.data()), *length);
        input = input.subspan(*length);

        return value;
    } else if constexpr (detail::is_std_vector_v<T>) {
        using ElementType = typename T::value_type;

        std::expected<LengthType, error> length = detail::read_length<ByteOrder, LengthType>(input);
        if (!length) {
            return std::unexpected(length.error());
        }

        T value;

        for (LengthType i = 0; i < *length; ++i) {
            std::expected<ElementType, error> element = detail::read<ByteOrder, ElementType>(input);
            if (!element) {
                return std::unexpected(element.error());
            }

            value.push_back(std::move(*element));
        }

        return value;
    } else if constexpr (detail::is_std_array_v<T>) {
        using ElementType = typename T::value_type;

        T value{};

        for (ElementType& slot : value) {
            std::expected<ElementType, error> element = detail::read<ByteOrder, ElementType>(input);
            if (!element) {
                return std::unexpected(element.error());
            }

            slot = std::move(*element);
        }

        return value;
    } else if constexpr (detail::is_std_pair_v<T>) {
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
    } else if constexpr (detail::is_map_v<T>) {
        using ElementType = std::pair<typename T::key_type, typename T::mapped_type>;

        std::expected<LengthType, error> length = detail::read_length<ByteOrder, LengthType>(input);
        if (!length) {
            return std::unexpected(length.error());
        }

        T value;

        for (LengthType i = 0; i < *length; ++i) {
            std::expected<ElementType, error> element = detail::read<ByteOrder, ElementType>(input);
            if (!element) {
                return std::unexpected(element.error());
            }

            value.insert_or_assign(std::move(element->first), std::move(element->second));
        }

        return value;
    } else if constexpr (detail::is_set_v<T>) {
        using ElementType = typename T::value_type;

        std::expected<LengthType, error> length = detail::read_length<ByteOrder, LengthType>(input);
        if (!length) {
            return std::unexpected(length.error());
        }

        T value;

        for (LengthType i = 0; i < *length; ++i) {
            std::expected<ElementType, error> element = detail::read<ByteOrder, ElementType>(input);
            if (!element) {
                return std::unexpected(element.error());
            }

            value.insert(std::move(*element));
        }

        return value;
    } else if constexpr (detail::is_std_variant_v<T>) {
        using IdType = decltype(detail::id_of<T, 0>());

        std::expected<IdType, error> message_id = detail::read<ByteOrder, IdType>(input);
        if (!message_id) {
            return std::unexpected(message_id.error());
        }

        template for (constexpr std::size_t index : detail::variant_indexes<T>()) {
            if (*message_id == detail::id_of<T, index>()) {
                using MessageType = std::variant_alternative_t<index, T>;

                std::expected<MessageType, error> message =
                    detail::read<ByteOrder, MessageType>(input);
                if (!message) {
                    return std::unexpected(message.error());
                }

                return T{std::in_place_index<index>, std::move(*message)};
            }
        }

        return std::unexpected(error::invalid_value);
    } else {
        constexpr std::endian struct_byte_order = detail::byte_order_of<T>(ByteOrder);

        T value{};

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using FieldType = [:std::meta::type_of(field):];
            using FieldLengthType = [:detail::length_type_of<field>():];

            std::expected<FieldType, error> field_value =
                detail::read<struct_byte_order, FieldType, FieldLengthType>(input);
            if (!field_value) {
                return std::unexpected(field_value.error());
            }

            value.[:field:] = std::move(*field_value);

            std::size_t padding_size = detail::padding_size_of(field);
            if (input.size() < padding_size) {
                return std::unexpected(error::input_too_small);
            }

            input = input.subspan(padding_size);
        }

        return value;
    }
}

}
