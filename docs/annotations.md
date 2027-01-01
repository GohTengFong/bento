# Annotations

Annotations change how a struct is packed. They use the C++26 `[[=value]]` syntax.

| Annotation | Goes on | Default |
|---|---|---|
| `bento::big_endian`, `bento::little_endian` | A struct | Little-endian |
| `bento::length<T>` | A string, vector or map field | `std::uint32_t` |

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

Strings, vectors and maps start with their length, stored in 4 bytes. Use `bento::length` to choose another size:

```cpp
struct Login {
    [[=bento::length<std::uint8_t>]] std::string user;
    std::string bio;
};
```

A value that is too long for its length is an error, and is never cut short.

`T` can be any unsigned integer type.

`bento::length` goes on a string, vector or map field. Putting it on anything else, including a struct, is a compile error.
