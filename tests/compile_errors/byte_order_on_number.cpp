#include <bento/bento.hpp>

#include <cstdint>

struct User {
    [[=bento::big_endian]] std::uint16_t age;
};

auto bytes = bento::pack(User{});
