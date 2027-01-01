# Using bento

This guide covers everything you can do with bento. For an overview and setup, see the [README](../README.md).

- [Encode and decode](#encode-and-decode)
- [Use your own buffer](#use-your-own-buffer)
- [Byte order](#byte-order)
- [Length size](#length-size)
- [Check a layout against a spec](#check-a-layout-against-a-spec)
- [Use your own classes](#use-your-own-classes)
- [Supported types](#supported-types)
- [Errors](#errors)

## Encode and decode

```cpp
struct User {
    std::uint32_t id;
    bool active;
    std::uint16_t age;
};

std::array<std::byte, 7> bytes = bento::encode(User{1000, true, 30});

std::expected<User, bento::error> user = bento::decode<User>(bytes);
```

If the struct contains a string or a vector, its size is only known at runtime, and encoding can fail. `encode` then returns a `std::expected`:

```cpp
struct Player {
    std::string name;
    std::vector<std::uint16_t> scores;
};

std::expected<std::vector<std::byte>, bento::error> bytes =
    bento::encode(Player{"Ana", {10, 20}});
```

## Use your own buffer

`encode_to` and `decode_to` work on memory you already have, such as a network buffer. Both return the number of bytes used, so you can handle several objects in a row:

```cpp
std::array<std::byte, 1500> buffer;

std::expected<std::size_t, bento::error> written = bento::encode_to(player, buffer);
if (!written) {
    return;
}

std::expected<std::size_t, bento::error> next =
    bento::encode_to(user, std::span(buffer).subspan(*written));
```

If `encode_to` fails, the buffer is unchanged. If `decode_to` fails, your object is unchanged.

## Byte order

Structs are little-endian unless you say otherwise. A nested struct uses its own annotation if it has one, and its parent's byte order if it doesn't:

```cpp
struct [[=bento::little_endian]] Location {
    std::uint16_t x;
    std::uint16_t y;
};

struct [[=bento::big_endian]] Packet {
    std::uint16_t id;
    Location location;
};
```

## Length size

Strings and vectors start with their length, stored in 4 bytes. Use `bento::length` to choose another size:

```cpp
struct Login {
    [[=bento::length<std::uint8_t>]] std::string user;
    std::string bio;
};
```

A value that is too long for its length is an error, and is never cut short.

## Check a layout against a spec

```cpp
static_assert(bento::wire_size<DnsHeader>() == 12);
```

`bento::wire_size(value)` gives the size of a particular object, and also works for types containing strings and vectors.

## Use your own classes

bento can't see the private fields of a class. Write a `bento::converter` to tell it which plain struct to use instead:

```cpp
class DateRange {
public:
    DateRange() = default;
    DateRange(std::int32_t start, std::int32_t end) : start_(start), end_(end) {}

    std::int32_t start() const { return start_; }
    std::int32_t end() const { return end_; }

private:
    std::int32_t start_ = 0;
    std::int32_t end_ = 0;
};

struct DateRangeData {
    std::int32_t start;
    std::int32_t end;
};

template<>
struct bento::converter<DateRange> {
    static DateRangeData to_data(const DateRange& range) {
        return {range.start(), range.end()};
    }

    static std::expected<DateRange, bento::error> from_data(const DateRangeData& data) {
        if (data.start > data.end) {
            return std::unexpected(bento::error::invalid_value);
        }

        return DateRange(data.start, data.end);
    }
};
```

A converter needs both functions:

| Function | Used when | Does |
|---|---|---|
| `to_data` | Encoding | Turns your class into the plain struct |
| `from_data` | Decoding | Turns the plain struct back into your class, or returns an error |

`DateRange` now works everywhere, including inside other structs, arrays and vectors:

```cpp
struct Booking {
    std::uint32_t id;
    DateRange dates;
};

std::expected<DateRange, bento::error> range =
    bento::decode<DateRange>(bento::encode(DateRange(3, 9)));
```

- The plain struct is an ordinary bento struct, so it can use `bento::big_endian` and `bento::length`.
- To use the class as a field or in an array, give it a default constructor.

## Supported types

| Type | Encoded as |
|---|---|
| Integers, `float`, `double` | Their bytes, in the struct's byte order |
| `bool` | 1 byte, which must be 0 or 1 |
| `enum`, `enum class` | Their underlying type, or 4 bytes if none is given |
| `std::byte` | 1 byte, with any value allowed |
| `std::array<T, N>` | `N` elements |
| `std::string` | Length, then characters |
| `std::vector<T>` | Length, then elements |
| Structs | Each field in order, with no padding |
| Classes with a `bento::converter` | The plain struct that the converter returns |

These can be combined freely, for example as a vector of structs that contain strings.

Structs must have public fields, and no base classes or constructors. For anything else, [write a converter](#use-your-own-classes).

Use fixed-width integers such as `std::uint32_t`, because the sizes of types like `long` differ between platforms.

## Errors

| `bento::error` | Meaning |
|---|---|
| `input_too_small` | The input ended before the value was complete |
| `output_too_small` | The buffer passed to `encode_to` is too small |
| `invalid_value` | A `bool` was not 0 or 1, an enum value does not exist, or a converter rejected the data |
| `length_too_large` | A string or vector is too long for its length size |
