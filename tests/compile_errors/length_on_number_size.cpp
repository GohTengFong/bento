#include <bento/bento.hpp>

#include <cstdint>

struct User {
    [[=bento::length_type<std::uint8_t>]] std::uint16_t age;
};

constexpr auto size = bento::wire_size<User>();
