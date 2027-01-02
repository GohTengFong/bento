#include <bento/bento.hpp>

#include <cstdint>

struct [[=bento::padding_after<2>]] User {
    std::uint16_t age;
};

auto bytes = bento::pack(User{});
