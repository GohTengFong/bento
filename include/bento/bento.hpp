#pragma once

#include <bento/types.hpp>
#include <bento/wire_size.hpp>
#include <bento/detail/defaults.hpp>
#include <bento/detail/fixed_size.hpp>
#include <bento/detail/read.hpp>
#include <bento/detail/write.hpp>

#include <array>
#include <cstddef>
#include <expected>
#include <span>
#include <utility>
#include <vector>

namespace bento {

template<typename T>
[[nodiscard]] auto pack(const T& value) {
    if constexpr (detail::has_fixed_wire_size<T>()) {
        std::array<std::byte, bento::wire_size<T>()> output;
        detail::write_to<detail::default_byte_order>(value, output.data());
        return output;
    } else {
        using Result = std::expected<std::vector<std::byte>, error>;

        if (!detail::has_valid_lengths(value)) {
            return Result(std::unexpected(error::length_too_large));
        }

        std::vector<std::byte> output(bento::wire_size(value));
        detail::write_to<detail::default_byte_order>(value, output.data());
        return Result(std::move(output));
    }
}

template<typename T>
[[nodiscard]] std::expected<std::size_t, error> pack_to(const T& value,
                                                        std::span<std::byte> output) {
    if (!detail::has_valid_lengths(value)) {
        return std::unexpected(error::length_too_large);
    }

    std::size_t size = bento::wire_size(value);

    if (output.size() < size) {
        return std::unexpected(error::output_too_small);
    }

    detail::write_to<detail::default_byte_order>(value, output.data());

    return size;
}

template<typename T>
[[nodiscard]] std::expected<T, error> unpack(std::span<const std::byte> input) {
    return detail::read<detail::default_byte_order, T>(input);
}

template<typename T>
[[nodiscard]] std::expected<std::size_t, error> unpack_to(std::span<const std::byte> input,
                                                          T& value) {
    std::size_t input_size = input.size();

    if constexpr (detail::can_prevalidate<T>()) {
        std::expected<void, error> result =
            detail::read_to<detail::default_byte_order>(input, value);
        if (!result) {
            return std::unexpected(result.error());
        }
    } else {
        std::expected<T, error> unpacked = detail::read<detail::default_byte_order, T>(input);
        if (!unpacked) {
            return std::unexpected(unpacked.error());
        }

        value = std::move(*unpacked);
    }

    return input_size - input.size();
}

}
