#include <bento/bento.hpp>

#include <cstdint>

struct Address {
    std::uint32_t zip;
};

struct Person {
    [[=bento::big_endian]] Address address;
};

auto bytes = bento::pack(Person{});
