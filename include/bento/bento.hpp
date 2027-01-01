#pragma once

#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <expected>
#include <meta>
#include <span>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace bento {

enum class error {
    input_too_small,
    output_too_small,
    invalid_value,
    length_too_large,
};

struct byte_order { std::endian value; };

inline constexpr byte_order big_endian{std::endian::big};
inline constexpr byte_order little_endian{std::endian::little};

struct length_prefix { std::meta::info type; };

template<typename T>
struct converter;

template<typename T>
    requires std::is_unsigned_v<T> && (!std::is_same_v<T, bool>)
inline constexpr length_prefix length{^^T};

namespace detail {

using default_length_type = std::uint32_t;

inline constexpr std::endian default_order = std::endian::little;

template<typename T>
inline constexpr bool is_std_string_v = std::is_same_v<T, std::string>;

template<typename T>
inline constexpr bool is_std_array_v = false;

template<typename T, std::size_t N>
inline constexpr bool is_std_array_v<std::array<T, N>> = true;

template<typename T>
inline constexpr bool is_std_vector_v = false;

template<typename T>
inline constexpr bool is_std_vector_v<std::vector<T>> = true;

template<typename T>
inline constexpr bool has_converter_v = requires { sizeof(converter<T>); };

template<typename T>
using converter_data_t = decltype(converter<T>::to_data(std::declval<const T&>()));

template<typename T>
consteval bool is_valid_converter() {
    constexpr bool has_to_data = requires(const T& value) { converter<T>::to_data(value); };

    static_assert(has_to_data, "bento: converter<T> needs a static to_data(const T&) function");

    if constexpr (has_to_data) {
        constexpr bool has_from_data = requires(const converter_data_t<T>& data) {
            { converter<T>::from_data(data) } -> std::same_as<std::expected<T, error>>;
        };

        static_assert(has_from_data,
                      "bento: converter<T> needs a static from_data(const Data&) function "
                      "that returns std::expected<T, bento::error>");
    }

    return true;
}

template<typename T>
using enum_integer_t =
    std::conditional_t<requires { T{0}; }, std::underlying_type_t<T>, std::int32_t>;

template<typename T>
consteval std::span<const std::meta::info> fields() {
    static_assert(std::is_class_v<T> && std::is_aggregate_v<T>,
                  "bento: unsupported type, write a bento::converter<T> for it");
    static_assert(std::meta::bases_of(^^T, std::meta::access_context::unchecked()).empty(),
                  "bento: structs with a base class are not supported");

    return std::define_static_array(
        std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::current()));
}

template<typename T>
consteval std::span<const std::meta::info> enumerators() {
    return std::define_static_array(std::meta::enumerators_of(^^T));
}

template<typename T>
consteval std::endian byte_order_of(std::endian parent_order) {
    std::vector<std::meta::info> annotations =
        std::meta::annotations_of_with_type(^^T, ^^byte_order);

    if (annotations.empty()) {
        return parent_order;
    }

    return std::meta::extract<byte_order>(annotations[0]).value;
}

template<std::meta::info Field>
consteval std::meta::info length_type_of() {
    using FieldType = [:std::meta::type_of(Field):];

    static_assert(is_std_string_v<FieldType> || is_std_vector_v<FieldType> ||
                      std::meta::annotations_of_with_type(Field, ^^length_prefix).empty(),
                  "bento: length<> only works on strings and vectors");

    std::vector<std::meta::info> annotations =
        std::meta::annotations_of_with_type(Field, ^^length_prefix);

    if (annotations.empty()) {
        return ^^default_length_type;
    }

    return std::meta::extract<length_prefix>(annotations[0]).type;
}

template<typename T>
consteval bool is_fixed_size() {
    if constexpr (has_converter_v<T>) {
        static_assert(detail::is_valid_converter<T>());

        return is_fixed_size<converter_data_t<T>>();
    } else if constexpr (std::is_arithmetic_v<T> || std::is_enum_v<T>) {
        return true;
    } else if constexpr (is_std_string_v<T> || is_std_vector_v<T>) {
        return false;
    } else if constexpr (is_std_array_v<T>) {
        return is_fixed_size<typename T::value_type>();
    } else {
        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using FieldType = [:std::meta::type_of(field):];

            if (!is_fixed_size<FieldType>()) {
                return false;
            }
        }

        return true;
    }
}

template<typename T>
[[nodiscard]] T swap_bytes(T value) {
    if constexpr (std::is_same_v<T, float>) {
        std::uint32_t bits = std::bit_cast<std::uint32_t>(value);
        return std::bit_cast<float>(std::byteswap(bits));
    } else if constexpr (std::is_same_v<T, double>) {
        std::uint64_t bits = std::bit_cast<std::uint64_t>(value);
        return std::bit_cast<double>(std::byteswap(bits));
    } else {
        return std::byteswap(value);
    }
}

}

template<typename T>
consteval std::size_t wire_size() {
    static_assert(detail::is_fixed_size<T>(),
                  "bento: this type has no fixed size, use wire_size(value) instead");

    if constexpr (detail::has_converter_v<T>) {
        return bento::wire_size<detail::converter_data_t<T>>();
    } else if constexpr (std::is_arithmetic_v<T>) {
        return sizeof(T);
    } else if constexpr (std::is_enum_v<T>) {
        return sizeof(detail::enum_integer_t<T>);
    } else if constexpr (detail::is_std_array_v<T>) {
        return std::tuple_size_v<T> * bento::wire_size<typename T::value_type>();
    } else {
        std::size_t size = 0;

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using FieldType = [:std::meta::type_of(field):];

            size += bento::wire_size<FieldType>();
        }

        return size;
    }
}

template<typename LengthType = detail::default_length_type, typename T>
std::size_t wire_size(const T& value) {
    if constexpr (detail::has_converter_v<T>) {
        return bento::wire_size(converter<T>::to_data(value));
    } else if constexpr (detail::is_fixed_size<T>()) {
        return bento::wire_size<T>();
    } else if constexpr (detail::is_std_string_v<T>) {
        return sizeof(LengthType) + value.size();
    } else if constexpr (detail::is_std_array_v<T>) {
        std::size_t size = 0;

        for (const auto& element : value) {
            size += bento::wire_size(element);
        }

        return size;
    } else if constexpr (detail::is_std_vector_v<T>) {
        std::size_t size = sizeof(LengthType);

        for (const auto& element : value) {
            size += bento::wire_size(element);
        }

        return size;
    } else {
        std::size_t size = 0;

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using FieldLengthType = [:detail::length_type_of<field>():];

            size += bento::wire_size<FieldLengthType>(value.[:field:]);
        }

        return size;
    }
}

namespace detail {

template<typename LengthType = default_length_type, typename T>
bool lengths_fit(const T& value) {
    if constexpr (has_converter_v<T>) {
        return detail::lengths_fit(converter<T>::to_data(value));
    } else if constexpr (is_fixed_size<T>()) {
        return true;
    } else if constexpr (is_std_string_v<T>) {
        return std::in_range<LengthType>(value.size());
    } else if constexpr (is_std_vector_v<T>) {
        if (!std::in_range<LengthType>(value.size())) {
            return false;
        }

        for (const auto& element : value) {
            if (!detail::lengths_fit(element)) {
                return false;
            }
        }

        return true;
    } else if constexpr (is_std_array_v<T>) {
        for (const auto& element : value) {
            if (!detail::lengths_fit(element)) {
                return false;
            }
        }

        return true;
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

template<std::endian ByteOrder, typename LengthType = default_length_type, typename T>
std::byte* write(const T& value, std::byte* output) {
    if constexpr (has_converter_v<T>) {
        return detail::write<ByteOrder>(converter<T>::to_data(value), output);
    } else if constexpr (std::is_arithmetic_v<T>) {
        T number = value;

        if constexpr (ByteOrder != std::endian::native) {
            number = detail::swap_bytes(number);
        }

        std::memcpy(output, &number, sizeof(T));

        return output + sizeof(T);
    } else if constexpr (std::is_enum_v<T>) {
        return detail::write<ByteOrder>(static_cast<enum_integer_t<T>>(value), output);
    } else if constexpr (is_std_string_v<T> || is_std_vector_v<T>) {
        output = detail::write<ByteOrder>(static_cast<LengthType>(value.size()), output);

        for (const auto& element : value) {
            output = detail::write<ByteOrder>(element, output);
        }

        return output;
    } else if constexpr (is_std_array_v<T>) {
        for (const auto& element : value) {
            output = detail::write<ByteOrder>(element, output);
        }

        return output;
    } else {
        constexpr std::endian struct_order = detail::byte_order_of<T>(ByteOrder);

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using FieldLengthType = [:detail::length_type_of<field>():];

            output = detail::write<struct_order, FieldLengthType>(value.[:field:], output);
        }

        return output;
    }
}

template<std::endian ByteOrder, typename T, typename LengthType = default_length_type>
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
    if constexpr (has_converter_v<T>) {
        static_assert(detail::is_valid_converter<T>());

        using DataType = converter_data_t<T>;

        std::expected<DataType, error> data = detail::read<ByteOrder, DataType>(input);
        if (!data) {
            return std::unexpected(data.error());
        }

        return converter<T>::from_data(*data);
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
        using IntegerType = enum_integer_t<T>;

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
    } else if constexpr (is_std_string_v<T>) {
        std::expected<LengthType, error> length = detail::read_length<ByteOrder, LengthType>(input);
        if (!length) {
            return std::unexpected(length.error());
        }

        std::string value(reinterpret_cast<const char*>(input.data()), *length);
        input = input.subspan(*length);

        return value;
    } else if constexpr (is_std_vector_v<T>) {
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
    } else if constexpr (is_std_array_v<T>) {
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
    } else {
        constexpr std::endian struct_order = detail::byte_order_of<T>(ByteOrder);

        T value{};

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using FieldType = [:std::meta::type_of(field):];

            using FieldLengthType = [:detail::length_type_of<field>():];

            std::expected<FieldType, error> field_value =
                detail::read<struct_order, FieldType, FieldLengthType>(input);
            if (!field_value) {
                return std::unexpected(field_value.error());
            }

            value.[:field:] = std::move(*field_value);
        }

        return value;
    }
}

}

template<typename T>
[[nodiscard]] auto encode(const T& value) {
    if constexpr (detail::is_fixed_size<T>()) {
        std::array<std::byte, bento::wire_size<T>()> output;
        detail::write<detail::default_order>(value, output.data());
        return output;
    } else {
        using Result = std::expected<std::vector<std::byte>, error>;

        if (!detail::lengths_fit(value)) {
            return Result(std::unexpected(error::length_too_large));
        }

        std::vector<std::byte> output(bento::wire_size(value));
        detail::write<detail::default_order>(value, output.data());
        return Result(std::move(output));
    }
}

template<typename T>
[[nodiscard]] std::expected<std::size_t, error> encode_to(const T& value,
                                                          std::span<std::byte> output) {
    if (!detail::lengths_fit(value)) {
        return std::unexpected(error::length_too_large);
    }

    std::size_t size = bento::wire_size(value);

    if (output.size() < size) {
        return std::unexpected(error::output_too_small);
    }

    detail::write<detail::default_order>(value, output.data());

    return size;
}

template<typename T>
[[nodiscard]] std::expected<T, error> decode(std::span<const std::byte> input) {
    return detail::read<detail::default_order, T>(input);
}

template<typename T>
[[nodiscard]] std::expected<std::size_t, error> decode_to(std::span<const std::byte> input,
                                                          T& value) {
    std::size_t input_size = input.size();

    std::expected<T, error> decoded = detail::read<detail::default_order, T>(input);
    if (!decoded) {
        return std::unexpected(decoded.error());
    }

    value = std::move(*decoded);

    return input_size - input.size();
}

}
