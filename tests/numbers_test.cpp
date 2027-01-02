#include "test_helpers.hpp"

#include <bento/bento.hpp>

#include <cstdint>
#include <format>
#include <limits>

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

static_assert(bento::wire_size<Reading>() == 12);
static_assert(bento::wire_size<Numbers>() == 30);
static_assert(bento::wire_size<std::uint32_t>() == 4);
static_assert(bento::wire_size<bool>() == 1);
static_assert(bento::detail::has_fixed_wire_size<bool>());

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
    check(bento::unpack<Numbers>(bento::pack_fixed(lowest)) == lowest, "lowest values: round trip");
    check(bento::unpack<Numbers>(bento::pack_fixed(highest)) == highest, "highest values: round trip");
}

void test_floating_point() {
    check_layout(Reading{1.0f, -2.5},
                 make_bytes(0, 0, 0x80, 0x3F, 0, 0, 0, 0, 0, 0, 0x04, 0xC0), "Reading");
    check_layout(BigReading{1.0f, -2.5},
                 make_bytes(0x3F, 0x80, 0, 0, 0xC0, 0x04, 0, 0, 0, 0, 0, 0), "BigReading");
}

void test_invalid_bool() {
    for (int value = 2; value < 256; ++value) {
        check_error<bool>(make_bytes(value), bento::error::invalid_value,
                          std::format("bool: {} is invalid", value));
    }
}

int main() {
    test_numbers();
    test_floating_point();
    test_invalid_bool();

    return report();
}
