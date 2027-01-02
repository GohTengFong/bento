#include <bento/bento.hpp>

#include <cstdint>
#include <string>

struct [[=bento::length_type<std::uint8_t>]] Player {
    std::string name;
};

auto bytes = bento::pack(Player{});
