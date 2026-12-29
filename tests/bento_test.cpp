#include <bento/bento.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <limits>
#include <print>
#include <span>
#include <string_view>

struct User {
    std::uint32_t id;
    bool active;
    std::uint16_t age;

    bool operator==(const User&) const = default;
};

struct [[=bento::big_endian]] BigUser {
    std::uint32_t id;
    bool active;
    std::uint16_t age;

    bool operator==(const BigUser&) const = default;
};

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

struct [[=bento::little_endian]] Location {
    std::uint16_t x;
    std::uint16_t y;

    bool operator==(const Location&) const = default;
};

struct Battery {
    std::uint16_t level;

    bool operator==(const Battery&) const = default;
};

struct [[=bento::big_endian]] Packet {
    std::uint16_t id;
    Location location;
    Battery battery;

    bool operator==(const Packet&) const = default;
};

struct Reading {
    float temperature;
    double pressure;

    bool operator==(const Reading&) const = default;
};

struct [[=bento::big_endian]] BigReading {
    float temperature;
    double pressure;

    bool operator==(const BigReading&) const = default;
};

struct Numbers {
    std::uint8_t u8;
    std::int8_t i8;
    std::uint16_t u16;
    std::int16_t i16;
    std::uint32_t u32;
    std::int32_t i32;
    std::uint64_t u64;
    std::int64_t i64;

    bool operator==(const Numbers&) const = default;
};

static_assert(sizeof(User) == 8);
static_assert(bento::wire_size<User>() == 7);
static_assert(bento::wire_size<Person>() == 7);
static_assert(bento::wire_size<Packet>() == 8);
static_assert(bento::wire_size<Reading>() == 12);
static_assert(bento::wire_size<Numbers>() == 30);
static_assert(bento::wire_size<std::uint32_t>() == 4);
static_assert(bento::wire_size<bool>() == 1);

int failures = 0;

void check(bool passed, std::string_view name) {
    if (!passed) {
        std::println("FAILED: {}", name);
        ++failures;
    }
}

template<typename... Values>
std::array<std::byte, sizeof...(Values)> make_bytes(Values... values) {
    return {static_cast<std::byte>(values)...};
}

template<typename T, std::size_t N>
void check_layout(const T& obj, const std::array<std::byte, N>& bytes, std::string_view name) {
    check(bento::encode(obj) == bytes, std::format("{}: encode", name));

    std::expected<T, bento::error> decoded = bento::decode<T>(bytes);
    check(decoded.has_value() && *decoded == obj, std::format("{}: decode", name));
}

template<typename T>
void check_error(std::span<const std::byte> bytes, bento::error expected, std::string_view name) {
    std::expected<T, bento::error> decoded = bento::decode<T>(bytes);
    check(!decoded.has_value() && decoded.error() == expected, name);
}

void test_numbers() {
    check_layout(std::uint32_t{1000}, make_bytes(0xE8, 0x03, 0x00, 0x00), "uint32");
    check_layout(std::int16_t{-2}, make_bytes(0xFE, 0xFF), "int16");
    check_layout(true, make_bytes(1), "true");
    check_layout(false, make_bytes(0), "false");

    Numbers lowest{
        0,
        std::numeric_limits<std::int8_t>::min(),
        0,
        std::numeric_limits<std::int16_t>::min(),
        0,
        std::numeric_limits<std::int32_t>::min(),
        0,
        std::numeric_limits<std::int64_t>::min(),
    };
    Numbers highest{
        std::numeric_limits<std::uint8_t>::max(),
        std::numeric_limits<std::int8_t>::max(),
        std::numeric_limits<std::uint16_t>::max(),
        std::numeric_limits<std::int16_t>::max(),
        std::numeric_limits<std::uint32_t>::max(),
        std::numeric_limits<std::int32_t>::max(),
        std::numeric_limits<std::uint64_t>::max(),
        std::numeric_limits<std::int64_t>::max(),
    };
    check(bento::decode<Numbers>(bento::encode(lowest)) == lowest, "lowest values: round trip");
    check(bento::decode<Numbers>(bento::encode(highest)) == highest, "highest values: round trip");
}

void test_structs() {
    check_layout(User{1000, true, 30}, make_bytes(0xE8, 0x03, 0, 0, 1, 30, 0), "User");
    check_layout(Person{{1000, true}, 30}, make_bytes(0xE8, 0x03, 0, 0, 1, 30, 0), "Person");
}

void test_byte_order() {
    check_layout(BigUser{1000, true, 30}, make_bytes(0, 0, 0x03, 0xE8, 1, 0, 30), "BigUser");
    check_layout(Packet{1, {2, 3}, {4}}, make_bytes(0, 1, 2, 0, 3, 0, 0, 4), "Packet");
    check_layout(Battery{4}, make_bytes(4, 0), "Battery");
}

void test_floating_point() {
    check_layout(Reading{1.0f, -2.5},
                 make_bytes(0, 0, 0x80, 0x3F, 0, 0, 0, 0, 0, 0, 0x04, 0xC0), "Reading");
    check_layout(BigReading{1.0f, -2.5},
                 make_bytes(0x3F, 0x80, 0, 0, 0xC0, 0x04, 0, 0, 0, 0, 0, 0), "BigReading");
}

void test_input_size() {
    std::array<std::byte, 8> bytes = bento::encode(Packet{1, {2, 3}, {4}});

    for (std::size_t size = 0; size < bytes.size(); ++size) {
        check_error<Packet>(std::span(bytes).first(size), bento::error::input_too_short,
                            std::format("Packet: {} bytes is too short", size));
    }

    std::array<std::byte, 3> longer = make_bytes(4, 0, 0xFF);
    check(bento::decode<Battery>(longer) == Battery{4}, "extra bytes are ignored");
}

void test_invalid_bool() {
    for (int value = 2; value < 256; ++value) {
        check_error<bool>(make_bytes(value), bento::error::invalid_input,
                          std::format("bool: {} is invalid", value));
    }

    check_error<User>(make_bytes(0, 0, 0, 0, 7, 0, 0), bento::error::invalid_input,
                      "User: invalid bool");
    check_error<Person>(make_bytes(0, 0, 0, 0, 7, 0, 0), bento::error::invalid_input,
                        "Person: invalid nested bool");
}

int main() {
    test_numbers();
    test_structs();
    test_byte_order();
    test_floating_point();
    test_input_size();
    test_invalid_bool();

    if (failures > 0) {
        std::println("{} checks failed", failures);
        return 1;
    }

    std::println("all tests passed");
    return 0;
}
