#include <bento/bento.hpp>

#include <cstdint>
#include <string>

struct Player {
    [[=bento::length_type<std::uint8_t>, =bento::length_type<std::uint16_t>]] std::string name;
};

auto bytes = bento::pack(Player{});
