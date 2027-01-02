#include "test_helpers.hpp"
#include "test_types.hpp"

#include <bento/bento.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <type_traits>
#include <vector>

struct [[=bento::big_endian]] Message {
    [[=bento::length_type<std::uint16_t>]] std::string title;
    [[=bento::length_type<std::uint8_t>]] std::vector<std::uint16_t> scores;
    [[=bento::length_type<std::uint8_t>]] std::vector<std::string> tags;
    [[=bento::length_type<std::uint64_t>]] std::string body;
    Login login;

    bool operator==(const Message&) const = default;
};

static_assert(
    std::is_same_v<typename [:bento::detail::length_type_of<^^Login::user>():], std::uint8_t>);
static_assert(
    std::is_same_v<typename [:bento::detail::length_type_of<^^Login::bio>():], std::uint32_t>);

void test_lengths() {
    check_layout(Login{"Ana", "hi"}, make_bytes(3, 'A', 'n', 'a', 2, 0, 0, 0, 'h', 'i'), "Login");
    check_layout(Login{}, make_bytes(0, 0, 0, 0, 0), "empty Login");

    check_layout(Message{"ok", {1, 2}, {"x"}, "!", {"Bo", ""}},
                 make_bytes(0, 2, 'o', 'k',
                            2, 0, 1, 0, 2,
                            1, 0, 0, 0, 1, 'x',
                            0, 0, 0, 0, 0, 0, 0, 1, '!',
                            2, 'B', 'o', 0, 0, 0, 0), "Message");

    Login longest{std::string(255, 'a'), ""};
    std::vector<std::byte> bytes = pack_bytes(longest);
    check(bytes.size() == 260, "longest Login: size");
    check(bytes[0] == std::byte{255}, "longest Login: length");
    check(bento::unpack<Login>(bytes) == longest, "longest Login: round trip");

    check_error<Login>(make_bytes(4, 'A', 'n', 'a'), bento::error::input_too_small,
                       "Login: missing characters");
    check_error<Message>(make_bytes(0, 0, 0, 0,
                                    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, '!'),
                         bento::error::input_too_small, "Message: huge length");
}

void test_length_too_large() {
    Login valid{std::string(255, 'a'), std::string(1000, 'b')};
    Login invalid{std::string(256, 'a'), ""};

    check(bento::unpack<Login>(pack_bytes(valid)) == valid, "255 characters fit");
    check_length_too_large(invalid, "256 characters");
    check_length_too_large(std::vector<Login>{valid, invalid}, "inside a vector");
    check_length_too_large(std::array<Login, 2>{valid, invalid}, "inside an array");

    Message message{};
    message.scores.resize(255);
    check(bento::unpack<Message>(pack_bytes(message)) == message, "255 elements fit");

    message.scores.resize(256);
    check_length_too_large(message, "256 elements");

    message.scores.clear();
    message.login = invalid;
    check_length_too_large(message, "inside a nested struct");

    message.login = {};
    message.title = std::string(65535, 'a');
    check(bento::unpack<Message>(pack_bytes(message)) == message, "65535 characters fit");

    message.title += 'a';
    check_length_too_large(message, "65536 characters");
}

int main() {
    test_lengths();
    test_length_too_large();

    return report();
}
