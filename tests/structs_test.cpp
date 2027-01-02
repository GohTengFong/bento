#include "test_helpers.hpp"
#include "test_types.hpp"

#include <bento/bento.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <span>
#include <type_traits>

struct Address {
    std::uint32_t zip;
    bool verified;

    bool operator==(const Address&) const = default;
};

struct Person {
    Address address;
    std::uint16_t age;

    bool operator==(const Person&) const = default;
};

struct [[=bento::big_endian]] Packet {
    std::uint16_t id;
    Location location;
    Battery battery;

    bool operator==(const Packet&) const = default;
};

static_assert(sizeof(User) == 8);
static_assert(bento::wire_size<User>() == 7);
static_assert(bento::wire_size<Person>() == 7);
static_assert(bento::wire_size<Packet>() == 8);
static_assert(std::is_same_v<decltype(bento::pack_fixed(User{})), std::array<std::byte, 7>>);

static_assert(std::is_same_v<decltype(bento::pack(User{})),
                             std::expected<std::vector<std::byte>, bento::error>>);

void test_structs() {
    check_layout(User{1000, true, 30}, make_bytes(0xE8, 0x03, 0, 0, 1, 30, 0), "User");
    check_layout(Person{{1000, true}, 30}, make_bytes(0xE8, 0x03, 0, 0, 1, 30, 0), "Person");
}

void test_byte_order() {
    check_layout(BigUser{1000, true, 30}, make_bytes(0, 0, 0x03, 0xE8, 1, 0, 30), "BigUser");
    check_layout(Packet{1, {2, 3}, {4}}, make_bytes(0, 1, 2, 0, 3, 0, 0, 4), "Packet");
    check_layout(Battery{4}, make_bytes(4, 0), "Battery");
}

void test_input_size() {
    std::array<std::byte, 8> bytes = bento::pack_fixed(Packet{1, {2, 3}, {4}});

    for (std::size_t size = 0; size < bytes.size(); ++size) {
        check_error<Packet>(std::span(bytes).first(size), bento::error::input_too_small,
                            std::format("Packet: {} bytes is too small", size));
    }

    std::array<std::byte, 3> longer = make_bytes(4, 0, 0xFF);
    check(bento::unpack<Battery>(longer) == Battery{4}, "extra bytes are ignored");
}

void test_invalid_field() {
    check_error<User>(make_bytes(0, 0, 0, 0, 7, 0, 0), bento::error::invalid_value,
                      "User: invalid bool");
    check_error<Person>(make_bytes(0, 0, 0, 0, 7, 0, 0), bento::error::invalid_value,
                        "Person: invalid nested bool");
}

int main() {
    test_structs();
    test_byte_order();
    test_input_size();
    test_invalid_field();

    return report();
}
