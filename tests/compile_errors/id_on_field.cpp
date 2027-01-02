#include <bento/bento.hpp>

#include <cstdint>

struct User {
    [[=bento::id('A')]] std::uint16_t age;
};

auto bytes = bento::pack(User{});
