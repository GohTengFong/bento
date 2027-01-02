# Basic usage

## Pack and unpack

```cpp
struct User {
    std::uint32_t id;
    bool active;
    std::uint16_t age;
};

std::array<std::byte, 7> bytes = bento::pack_fixed(User{1000, true, 30});

std::expected<User, bento::error> user = bento::unpack<User>(bytes);
```

Use `pack_fixed` for a fixed wire size. It returns a `std::array` and rejects variable-size types at compile time.

`pack` works for both fixed and variable sizes. It always returns a vector inside `std::expected` (see [errors](errors.md)).

```cpp
struct Player {
    std::string name;
    std::vector<std::uint16_t> scores;
};

std::expected<std::vector<std::byte>, bento::error> bytes =
    bento::pack(Player{"Ana", {10, 20}});
```

## Use your own buffer

`pack_to` and `unpack_to` work on memory you already have, such as a network buffer. Both return the number of bytes used, so you can handle several objects in a row:

```cpp
std::array<std::byte, 1500> buffer;

std::expected<std::size_t, bento::error> written = bento::pack_to(player, buffer);
if (!written) {
    return;
}

std::expected<std::size_t, bento::error> next =
    bento::pack_to(user, std::span(buffer).subspan(*written));
```

If `pack_to` fails, the buffer is unchanged. If `unpack_to` fails, your object is unchanged.

## Check a layout against a spec

```cpp
static_assert(bento::wire_size<DnsHeader>() == 12);
```

`bento::wire_size(value)` gives the size of a particular object, and also works for types containing strings, vectors, sets, maps and variants.

## Supported types

| Type | Packed as |
|---|---|
| Integers, `float`, `double` | Their bytes, in the struct's [byte order](annotations.md#byte-order) |
| `bool` | 1 byte, which must be 0 or 1 |
| `enum`, `enum class` | Their underlying type, or 4 bytes if none is given |
| `std::byte` | 1 byte, with any value allowed |
| `std::array<T, N>` | `N` elements |
| `std::string` | [Length](annotations.md#length-size), then characters |
| `std::vector<T>` | Length, then elements |
| `std::set<T>`, `std::unordered_set<T>` | Length, then elements |
| `std::pair<A, B>` | First value, then second |
| `std::map<K, V>`, `std::unordered_map<K, V>` | Length, then each key and its value |
| `std::variant<A, B>` | [ID](messages.md#ids), then the value |
| Structs | Each field in order, with no gaps unless you [add padding](annotations.md#padding) |
| Classes with a `bento::recipe` | The plain struct that the recipe returns |

These can be combined freely, for example as a vector of structs that contain strings.

If the input contains the same map key twice, the last value is kept. If a set contains the same element twice, one is kept.

`std::unordered_map` and `std::unordered_set` have no fixed order, so two equal ones can pack to different bytes. Use `std::map` or `std::set` if you compare or hash the result.

Structs must have public fields, and no base classes or constructors. For anything else, [write a recipe](custom-classes.md).

Use fixed-width integers such as `std::uint32_t`, because the sizes of types like `long` differ between platforms.
