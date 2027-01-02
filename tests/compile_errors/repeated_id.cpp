#include <bento/bento.hpp>

#include <cstdint>

struct [[=bento::id('A'), =bento::id(2)]] User {
    std::uint16_t age;
};

auto bytes = bento::pack(User{});
