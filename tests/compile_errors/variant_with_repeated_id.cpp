#include <bento/bento.hpp>

#include <cstdint>
#include <variant>

struct [[=bento::id('A')]] AddOrder {
    std::uint16_t price;
};

struct [[=bento::id('A')]] DeleteOrder {
    std::uint8_t order;
};

auto bytes = bento::pack(std::variant<AddOrder, DeleteOrder>{});
