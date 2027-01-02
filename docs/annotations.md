# Annotations

Annotations change how a struct is packed. They use the C++26 `[[=value]]` syntax.

| Annotation | Goes on | Default |
|---|---|---|
| `bento::big_endian`, `bento::little_endian` | A struct | Little-endian |
| `bento::length_type<T>` | A string, vector, set or map field | `std::uint32_t` |
| `bento::padding_after<N>` | Any field | No padding |
| `bento::id(value)` | A struct in a `std::variant`, see [messages](messages.md) | Position in the variant |

A field can have several annotations, separated by commas. Using the same kind twice is a compile error.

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

These annotations go on a struct. Putting one on a field is a compile error.

## Length size

Strings, vectors, sets and maps start with their length, stored in 4 bytes. Use `bento::length_type` to choose another size:

```cpp
struct Login {
    [[=bento::length_type<std::uint8_t>]] std::string user;
    std::string bio;
};
```

A value that is too long for its length is an error, and is never cut short.

`T` can be any unsigned integer type.

`bento::length_type` goes on a string, vector, set or map field. Putting it on anything else, including a struct, is a compile error.

## Padding

Structs are packed with no gaps. Use `bento::padding_after` to add unused bytes after a field:

```cpp
struct Header {
    [[=bento::padding_after<3>]] std::uint8_t version;
    std::uint16_t size;
};
```

`Header{1, 5}` packs to `01 00 00 00 05 00`.

Padding is written as zeros. When unpacking, it is skipped and can hold any bytes.

After a string, vector, set or map, the padding is always the same size, however long the value is.

`bento::padding_after` goes on a field. Putting it on a struct is a compile error.
