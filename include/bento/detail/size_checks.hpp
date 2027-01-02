#pragma once

#include <bento/detail/fixed_size.hpp>

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>

namespace bento {

template<typename T>
consteval std::size_t wire_size();

}

namespace bento::detail {

struct wire_size_overflow : std::overflow_error {
    wire_size_overflow() : std::overflow_error("bento: wire size exceeds size_t") {}
};

constexpr std::size_t add_size(std::size_t left, std::size_t right) {
    if (right > std::numeric_limits<std::size_t>::max() - left) {
        throw wire_size_overflow{};
    }

    return left + right;
}

constexpr std::size_t multiply_size(std::size_t count, std::size_t width) {
    if (width != 0 && count > std::numeric_limits<std::size_t>::max() / width) {
        throw wire_size_overflow{};
    }

    return count * width;
}

// A zero-byte element consumes no input, so remaining bytes cannot bound its count.
inline constexpr std::size_t max_zero_width_count = 65536;

template<typename T>
consteval std::size_t minimum_element_size() {
    if constexpr (detail::has_fixed_wire_size<T>()) {
        return bento::wire_size<T>();
    } else {
        // Variable-size values include at least one prefix or variant ID.
        return 1;
    }
}

template<typename Element, typename Count>
constexpr bool has_valid_element_count(Count count) {
    if constexpr (detail::minimum_element_size<Element>() == 0) {
        return count <= detail::max_zero_width_count;
    } else {
        return std::in_range<std::size_t>(count);
    }
}

}
