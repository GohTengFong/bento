#pragma once

#include <bento/bento.hpp>

#include <array>
#include <cstdint>
#include <string>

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

struct [[=bento::little_endian]] Location {
    std::uint16_t x;
    std::uint16_t y;

    bool operator==(const Location&) const = default;
};

struct Battery {
    std::uint16_t level;

    bool operator==(const Battery&) const = default;
};

enum class Side : std::uint8_t {
    buy = 1,
    sell = 2,
};

enum class Status {
    active = 1,
    closed = 2,
};

enum Level {
    low = -1,
    high = 1,
};

struct [[=bento::big_endian]] Order {
    std::uint16_t id;
    Side side;
    Status status;
    Level level;

    bool operator==(const Order&) const = default;
};

struct Player {
    std::string name;
    std::uint16_t score;
    std::array<std::string, 2> tags;

    bool operator==(const Player&) const = default;
};

struct Login {
    [[=bento::length_type<std::uint8_t>]] std::string user;
    std::string bio;

    bool operator==(const Login&) const = default;
};
