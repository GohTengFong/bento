#include <bento/bento.hpp>

#include <cstdint>
#include <string>

struct [[=bento::length<std::uint8_t>]] Player {
    std::string name;
};

auto bytes = bento::pack(Player{});
