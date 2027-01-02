#include "test_helpers.hpp"

#include <bento/bento.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <map>
#include <span>
#include <string>
#include <vector>

struct Header {
    [[=bento::padding_after<3>]] std::uint8_t version;
    [[=bento::padding_after<2>]] std::uint16_t size;

    bool operator==(const Header&) const = default;
};

struct [[=bento::big_endian]] Frame {
    [[=bento::padding_after<1>]] Header header;
    [[=bento::padding_after<2>]] std::array<std::uint16_t, 2> codes;
    [[=bento::padding_after<0>]] std::uint8_t end;

    bool operator==(const Frame&) const = default;
};

struct Message {
    [[=bento::length_type<std::uint8_t>, =bento::padding_after<1>]] std::string title;
    [[=bento::padding_after<2>]] std::vector<std::uint8_t> body;
    [[=bento::padding_after<1>, =bento::length_type<std::uint8_t>]] std::map<std::uint8_t, bool> flags;
    std::uint8_t end;

    bool operator==(const Message&) const = default;
};

struct MatchesMemory {
    std::uint32_t id;
    [[=bento::padding_after<1>]] bool active;
    std::uint16_t age;
};

static_assert(bento::wire_size<Header>() == 8);
static_assert(bento::wire_size<Frame>() == 16);
static_assert(bento::wire_size<MatchesMemory>() == sizeof(MatchesMemory));
static_assert(!bento::detail::has_fixed_wire_size<Message>());

void test_fixed_size() {
    check_layout(Header{1, 5}, make_bytes(1, 0, 0, 0, 5, 0, 0, 0), "Header");
    check_layout(Frame{{1, 5}, {2, 3}, 4},
                 make_bytes(1, 0, 0, 0, 0, 5, 0, 0, 0, 0, 2, 0, 3, 0, 0, 4), "Frame");
    check_layout(std::array<Header, 2>{{{1, 5}, {2, 6}}},
                 make_bytes(1, 0, 0, 0, 5, 0, 0, 0, 2, 0, 0, 0, 6, 0, 0, 0), "array of Headers");
}

void test_runtime_size() {
    check_layout(Message{"hi", {7, 8}, {{1, true}}, 9},
                 make_bytes(2, 'h', 'i', 0,
                            2, 0, 0, 0, 7, 8, 0, 0,
                            1, 1, 1, 0,
                            9), "Message");
    check_layout(Message{"", {}, {}, 9},
                 make_bytes(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 9), "empty Message");
    check_layout(std::vector<Header>{{1, 5}, {2, 6}},
                 make_bytes(2, 0, 0, 0,
                            1, 0, 0, 0, 5, 0, 0, 0,
                            2, 0, 0, 0, 6, 0, 0, 0), "vector of Headers");
}

void test_padding_is_zeroed() {
    std::array<std::byte, 9> buffer;
    buffer.fill(std::byte{0xFF});

    check(bento::pack_to(Header{1, 5}, buffer) == 8, "pack_to: size includes padding");
    check(buffer == make_bytes(1, 0, 0, 0, 5, 0, 0, 0, 0xFF), "pack_to: padding is zeroed");
}

void test_padding_is_not_checked() {
    check(bento::unpack<Header>(make_bytes(1, 9, 9, 9, 5, 0, 9, 9)) == Header{1, 5},
          "padding can hold any bytes");
}

void test_input_too_small() {
    std::array<std::byte, 8> header = bento::pack_fixed(Header{1, 5});
    for (std::size_t size = 0; size < header.size(); ++size) {
        check_error<Header>(std::span(header).first(size), bento::error::input_too_small,
                            std::format("Header: {} bytes is too small", size));
    }

    std::vector<std::byte> message = pack_bytes(Message{"hi", {7, 8}, {{1, true}}, 9});
    for (std::size_t size = 0; size < message.size(); ++size) {
        check_error<Message>(std::span(message).first(size), bento::error::input_too_small,
                             std::format("Message: {} bytes is too small", size));
    }
}

int main() {
    test_fixed_size();
    test_runtime_size();
    test_padding_is_zeroed();
    test_padding_is_not_checked();
    test_input_too_small();

    return report();
}
