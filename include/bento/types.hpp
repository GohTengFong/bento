#pragma once

#include <bit>
#include <cstddef>
#include <meta>
#include <type_traits>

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
    requires std::is_unsigned_v<T> && (!std::is_same_v<T, bool>)
inline constexpr length_prefix length{^^T};

struct padding { std::size_t size; };

template<std::size_t Size>
inline constexpr padding padding_after{Size};

template<typename T>
    requires std::is_integral_v<T> || std::is_enum_v<T>
struct id { T value; };

template<typename T>
struct recipe;

}
