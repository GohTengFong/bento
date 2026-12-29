#pragma once

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <expected>
#include <meta>
#include <span>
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
consteval std::span<const std::meta::info> fields() {
    static_assert(std::is_class_v<T> && std::is_aggregate_v<T>,
                  "bento: unsupported type");
    static_assert(std::meta::bases_of(^^T, std::meta::access_context::unchecked()).empty(),
                  "bento: structs with a base class are not supported");

    return std::define_static_array(
        std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::current()));
}

template<typename T>
consteval std::endian order_of(std::endian parent) {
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

}

template<typename T>
consteval std::size_t wire_size() {
    if constexpr (std::is_arithmetic_v<T>) {
        return sizeof(T);
    } else {
        std::size_t size = 0;

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using F = [:std::meta::type_of(field):];

            size += wire_size<F>();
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
    } else {
        constexpr std::endian order = detail::order_of<T>(ByteOrder);

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            bytes = detail::write<order>(obj.[:field:], bytes);
        }

        return bytes;
    }
}

template<std::endian ByteOrder, typename T>
std::expected<T, error> read(std::span<const std::byte> bytes) {
    if constexpr (std::is_arithmetic_v<T>) {
        if (bytes.size() < sizeof(T)) {
            return std::unexpected(error::input_too_short);
        }

        if constexpr (std::is_same_v<T, bool>) {
            std::uint8_t value = std::to_integer<std::uint8_t>(bytes[0]);

            if (value > 1) {
                return std::unexpected(error::invalid_input);
            }

            return value == 1;
        } else {
            T value;
            std::memcpy(&value, bytes.data(), sizeof(T));

            if constexpr (ByteOrder != std::endian::native) {
                value = detail::swap_bytes(value);
            }

            return value;
        }
    } else {
        constexpr std::endian order = detail::order_of<T>(ByteOrder);

        T obj{};

        template for (constexpr std::meta::info field : detail::fields<T>()) {
            using F = [:std::meta::type_of(field):];

            std::expected<F, error> value = detail::read<order, F>(bytes);
            if (!value) {
                return std::unexpected(value.error());
            }

            obj.[:field:] = *value;
            bytes = bytes.subspan(wire_size<F>());
        }

        return obj;
    }
}

}

template<typename T>
[[nodiscard]] std::array<std::byte, wire_size<T>()> encode(const T& obj) {
    std::array<std::byte, wire_size<T>()> bytes;
    detail::write<detail::default_order>(obj, bytes.data());
    return bytes;
}

template<typename T>
[[nodiscard]] std::expected<T, error> decode(std::span<const std::byte> bytes) {
    return detail::read<detail::default_order, T>(bytes);
}

}
