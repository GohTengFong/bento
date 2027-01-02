#pragma once

#include <bento/bento.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <expected>
#include <format>
#include <print>
#include <ranges>
#include <span>
#include <string_view>
#include <vector>

inline int failures = 0;

inline void check(bool passed, std::string_view name) {
    if (!passed) {
        std::println("FAILED: {}", name);
        ++failures;
    }
}

template<typename... Values>
std::array<std::byte, sizeof...(Values)> make_bytes(Values... values) {
    return {static_cast<std::byte>(values)...};
}

template<typename T>
std::vector<std::byte> pack_bytes(const T& value) {
    if constexpr (bento::detail::has_fixed_wire_size<T>()) {
        auto fixed = bento::pack_fixed(value);
        auto packed = bento::pack(value);
        check(packed && std::ranges::equal(*packed, fixed), "pack matches pack_fixed");
        return {fixed.begin(), fixed.end()};
    }

    return bento::pack(value).value_or(std::vector<std::byte>{});
}

template<typename T>
void check_error(std::span<const std::byte> bytes, bento::error expected, std::string_view name) {
    std::expected<T, bento::error> unpacked = bento::unpack<T>(bytes);
    check(!unpacked.has_value() && unpacked.error() == expected, name);
}

template<typename T, std::size_t N>
void check_layout(const T& value, const std::array<std::byte, N>& bytes, std::string_view name) {
    check(bento::wire_size(value) == N, std::format("{}: wire size", name));
    check(std::ranges::equal(pack_bytes(value), bytes), std::format("{}: pack", name));

    std::expected<T, bento::error> unpacked = bento::unpack<T>(bytes);
    check(unpacked.has_value() && *unpacked == value, std::format("{}: unpack", name));

    for (std::size_t size = 0; size < N; ++size) {
        check_error<T>(std::span(bytes).first(size), bento::error::input_too_small,
                       std::format("{}: {} bytes is too small", name, size));
    }
}

template<typename T>
void check_length_too_large(const T& value, std::string_view name) {
    std::expected<std::vector<std::byte>, bento::error> packed = bento::pack(value);
    check(!packed.has_value() && packed.error() == bento::error::length_too_large,
          std::format("{}: pack", name));

    std::vector<std::byte> output(bento::wire_size(value), std::byte{0xAA});
    std::expected<std::size_t, bento::error> written = bento::pack_to(value, output);
    check(!written.has_value() && written.error() == bento::error::length_too_large,
          std::format("{}: pack_to", name));
    check(std::ranges::count(output, std::byte{0xAA}) == std::ssize(output),
          std::format("{}: output is unchanged", name));
}

inline int report() {
    if (failures > 0) {
        std::println("{} checks failed", failures);
        return 1;
    }

    std::println("all tests passed");
    return 0;
}
