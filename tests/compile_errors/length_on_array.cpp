#include <bento/bento.hpp>

#include <array>
#include <cstdint>

struct Stock {
    [[=bento::length<std::uint8_t>]] std::array<std::uint8_t, 4> symbol;
};

auto bytes = bento::pack(Stock{});
