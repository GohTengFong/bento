# Errors

bento reports bad data while your program runs, and mistakes in your structs when it compiles.

## While running

Functions that can fail return a `std::expected`:

```cpp
std::expected<User, bento::error> user = bento::unpack<User>(bytes);
if (!user) {
    return user.error();
}
```

| `bento::error` | Meaning |
|---|---|
| `input_too_small` | The input ended before the value was complete |
| `output_too_small` | The buffer passed to `pack_to` is too small |
| `invalid_value` | A `bool` was not 0 or 1, an enum value does not exist, a variant ID is not in the list, or a recipe rejected the data |
| `length_too_large` | The count exceeds its prefix or the zero-byte element limit, or the packed size overflows |

For containers whose elements take zero bytes on the wire, packing and unpacking accept at most 65,536 elements per container. The remaining input cannot bound these counts.

If a size exceeds `std::size_t`, `wire_size(value)` throws `std::overflow_error`. The fixed-size overload rejects overflow at compile time.

## When compiling

| Message | What to do |
|---|---|
| `unsupported type, write a bento::recipe<T> for it` | [Write a recipe](custom-classes.md) |
| `structs with a base class are not supported` | Copy the base's fields into the struct, or [write a recipe](custom-classes.md) |
| `length_type<> only works on strings, vectors, sets and maps` | Remove `bento::length_type` from that field |
| `length_type<> goes on a field, not on a struct` | Move `bento::length_type` to a string, vector, set or map field |
| `byte order goes on a struct, not on a field` | Move the annotation to the struct |
| `padding_after<> goes on a field, not on a struct` | Move `bento::padding_after` to a field |
| `id goes on a struct, not on a field` | Move `bento::id` to the struct |
| `give every type in a variant an id, or none of them` | Add the missing `bento::id` |
| `two types in a variant have the same id` | Change one of the IDs |
| `ids in a variant must have the same type` | Use the same enum, or the same number type, for all of them |
| `the same kind of annotation is used twice` | Keep only one of them |
| `<type> needs a default constructor` | Add one to your class, see [custom classes](custom-classes.md) |
| `this type has no fixed size, use wire_size(value) instead` | Call `bento::wire_size(value)` with an object |
