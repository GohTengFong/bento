#include <bento/bento.hpp>

#include <cstdint>

struct [[=bento::big_endian, =bento::little_endian]] User {
    std::uint16_t age;
};

auto bytes = bento::pack(User{});
