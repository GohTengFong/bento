#pragma once

#include <bit>
#include <cstdint>
#include <type_traits>

namespace bento::detail {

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
