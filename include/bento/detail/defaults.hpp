#pragma once

#include <bit>
#include <cstdint>

namespace bento::detail {

using default_length_type = std::uint32_t;

inline constexpr std::endian default_byte_order = std::endian::little;

}
