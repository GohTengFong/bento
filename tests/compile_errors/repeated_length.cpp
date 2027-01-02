#include <bento/bento.hpp>

#include <cstdint>
#include <string>

struct Player {
    [[=bento::length<std::uint8_t>, =bento::length<std::uint16_t>]] std::string name;
};

auto bytes = bento::pack(Player{});
