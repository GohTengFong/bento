#include <bento/bento.hpp>

#include <cstdint>
#include <string>

struct Address {
    std::string street;
};

struct Person {
    [[=bento::length_type<std::uint8_t>]] Address address;
};

auto bytes = bento::pack(Person{});
