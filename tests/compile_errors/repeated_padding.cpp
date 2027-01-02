#include <bento/bento.hpp>

#include <cstdint>

struct User {
    [[=bento::padding_after<3>, =bento::padding_after<1>]] std::uint16_t age;
};

auto bytes = bento::pack(User{});
