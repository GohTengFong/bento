#include <bento/bento.hpp>

#include <cstdint>

struct User {
    [[=bento::length<std::uint8_t>]] std::uint16_t age;
};

auto bytes = bento::pack(User{});
