#pragma once

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <expected>
#include <meta>
#include <span>
#include <string>
#include <type_traits>
#include <vector>

namespace bento {

enum class error {
    input_too_short,
    invalid_input,
};

struct byte_order { std::endian value; };

inline constexpr byte_order big_endian{std::endian::big};
inline constexpr byte_order little_endian{std::endian::little};

namespace detail {

inline constexpr std::endian default_order = std::endian::little;

template<typename T>
inline constexpr bool is_std_array_v = false;

template<typename T, std::size_t N>
inline constexpr bool is_std_array_v<std::array<T, N>> = true;

template<typename T>
inline constexpr bool is_std_vector_v = false;

template<typename T>
inline constexpr bool is_std_vector_v<std::vector<T>> = true;

template<typename T>
using enum_integer_t =
    std::conditional_t<requires { T{0}; }, std::underlying_type_t<T>, std::int32_t>;

template<typename T>
consteval std::span<const std::meta::info> fields() {
    static_assert(std::is_class_v<T> && std::is_aggregate_v<T>,
                  "bento: unsupported type");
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
consteval std::endian byte_order_of(std::endian parent) {
    std::vector<std::meta::info> list = std::meta::annotations_of_with_type(^^T, ^^byte_order);

    if (!list.empty()) {
        return std::meta::extract<byte_order>(list[0]).value;
    }

    return parent;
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

template<typename T>
consteval bool is_fixed_size() {
    if constexpr (std::is_arithmetic_v<T> or std::is_enum_v<T>) {
        return true;
    } else if constexpr (std::is_same_v<T, std::string> or detail::is_std_vector_v<T>) {
        return false;
    } else if constexpr (detail::is_std_array_v<T>) {
        return is_fixed_size<typename T::value_type>();
    } else {        
        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using Field = [:std::meta::type_of(field):];

            if (!is_fixed_size<Field>()) {
                return false;
            }
        }

        return true;
    }    
}

}

template<typename T>
consteval std::size_t wire_size() {
    if constexpr (std::is_arithmetic_v<T>) {
        return sizeof(T);
    } else if constexpr (std::is_enum_v<T>) {
        return sizeof(detail::enum_integer_t<T>);
    } else if constexpr (detail::is_std_array_v<T>) {
        return std::tuple_size_v<T> * wire_size<typename T::value_type>();
    } else {
        std::size_t size = 0;

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using Field = [:std::meta::type_of(field):];

            size += wire_size<Field>();
        }

        return size;
    }
}

template<typename T>
std::size_t wire_size(const T& obj) {
    if constexpr (std::is_arithmetic_v<T> or std::is_enum_v<T>) {
        return wire_size<T>();
    } else if constexpr (detail::is_std_array_v<T>) {
        std::size_t size = 0;

        for (const auto& element : obj) {
            size += bento::wire_size(element);
        }

        return size;
    } else if constexpr (std::is_same_v<T, std::string>) {
        return sizeof(std::uint32_t) + obj.size();
    } else if constexpr (detail::is_std_vector_v<T>) {
        std::size_t size = sizeof(std::uint32_t);

        for (const auto& element : obj) {
            size += bento::wire_size(element);
        }        

        return size;
    } else {
        std::size_t size = 0;

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            size += bento::wire_size(obj.[:field:]);
        }

        return size;
    }
}

namespace detail {

template<std::endian ByteOrder, typename T>
std::byte* write(const T& obj, std::byte* bytes) {
    if constexpr (std::is_arithmetic_v<T>) {
        T value = obj;

        if constexpr (ByteOrder != std::endian::native) {
            value = detail::swap_bytes(value);
        }

        std::memcpy(bytes, &value, sizeof(T));

        return bytes + sizeof(T);
    } else if constexpr (std::is_enum_v<T>) {
        return detail::write<ByteOrder>(static_cast<detail::enum_integer_t<T>>(obj), bytes);
    } else if constexpr (detail::is_std_array_v<T>) {
        for (const auto& element : obj) {
            bytes = detail::write<ByteOrder>(element, bytes);
        }

        return bytes;
    } else if constexpr (std::is_same_v<T, std::string> or detail::is_std_vector_v<T>) {
        std::uint32_t length = static_cast<uint32_t>(obj.size());

        bytes = detail::write<ByteOrder>(length, bytes);
        
        for (const auto& ch : obj) {
            bytes = detail::write<ByteOrder>(ch, bytes);
        }

        return bytes;
    } else {
        constexpr std::endian order = detail::byte_order_of<T>(ByteOrder);

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            bytes = detail::write<order>(obj.[:field:], bytes);
        }

        return bytes;
    }
}

template<std::endian ByteOrder, typename T>
std::expected<T, error> read(std::span<const std::byte>& bytes) {
    if constexpr (std::is_arithmetic_v<T>) {
        if (bytes.size() < sizeof(T)) {
            return std::unexpected(error::input_too_short);
        }

        if constexpr (std::is_same_v<T, bool>) {
            std::uint8_t value = std::to_integer<std::uint8_t>(bytes[0]);

            if (value > 1) {
                return std::unexpected(error::invalid_input);
            }

            bytes = bytes.subspan(sizeof(T));            

            return value == 1;
        } else {
            T value;
            std::memcpy(&value, bytes.data(), sizeof(T));

            if constexpr (ByteOrder != std::endian::native) {
                value = detail::swap_bytes(value);
            }

            bytes = bytes.subspan(sizeof(T));

            return value;
        }
    } else if constexpr (std::is_enum_v<T>) {
        using Integer = detail::enum_integer_t<T>;

        std::expected<Integer, error> value = detail::read<ByteOrder, Integer>(bytes);
        if (!value) {
            return std::unexpected(value.error());
        }

        template for (constexpr std::meta::info enumerator : detail::enumerators<T>()) {
            if (static_cast<Integer>([:enumerator:]) == *value) {
                return [:enumerator:];
            }
        }

        return std::unexpected(error::invalid_input);
    } else if constexpr (detail::is_std_array_v<T>) {
        using Element = typename T::value_type;

        T obj{};

        for (Element& element : obj) {
            std::expected<Element, error> value = detail::read<ByteOrder, Element>(bytes);
            if (!value) {
                return std::unexpected(value.error());
            }

            element = *value;
        }

        return obj;
    } else if constexpr (std::is_same_v<T, std::string>) {
        std::expected<std::uint32_t, error> length = detail::read<ByteOrder, std::uint32_t>(bytes);
        if (!length) {
            return std::unexpected(length.error());
        }

        if (*length > bytes.size()) {
            return std::unexpected(error::input_too_short);
        }

        std::string obj(reinterpret_cast<const char*>(bytes.data()), *length);

        bytes = bytes.subspan(*length);

        return obj;
    } else if constexpr (detail::is_std_vector_v<T>) {
        std::expected<std::uint32_t, error> length = detail::read<ByteOrder, std::uint32_t>(bytes);
        if (!length) {
            return std::unexpected(length.error());
        }

        if (*length > bytes.size()) {
            return std::unexpected(error::input_too_short);
        }
        
        using Element = typename T::value_type;

        T obj;

        for (std::uint32_t i = 0; i < *length; ++i) {
            std::expected<Element, error> value = detail::read<ByteOrder, Element>(bytes);
            if (!value) {
                return std::unexpected(value.error());
            }

            obj.push_back(*value);
        }

        return obj;        
    } else {
        constexpr std::endian order = detail::byte_order_of<T>(ByteOrder);

        T obj{};

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using Field = [:std::meta::type_of(field):];

            std::expected<Field, error> value = detail::read<order, Field>(bytes);
            if (!value) {
                return std::unexpected(value.error());
            }

            obj.[:field:] = *value;
        }

        return obj;
    }
}

}

template<typename T>
[[nodiscard]] auto encode(const T& obj) {
    if constexpr (detail::is_fixed_size<T>()) {
        std::array<std::byte, wire_size<T>()> bytes;
        detail::write<detail::default_order>(obj, bytes.data());
        return bytes;
    } else {
        std::vector<std::byte> bytes(wire_size(obj));
        detail::write<detail::default_order>(obj, bytes.data());
        return bytes;        
    }
}

template<typename T>
[[nodiscard]] std::expected<T, error> decode(std::span<const std::byte> bytes) {
    return detail::read<detail::default_order, T>(bytes);
}

}
