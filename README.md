# bento

A C++ serialization library that converts between declared structs and their binary representation.

## Functional Requirements
1. Decode bytes into a declared struct, supporting nested structs
2. Encode a struct into bytes
4. Support big-endian and little-endian, chosen per struct (default: little-endian)
5. Support fixed-width integers (8 to 64 bits, signed and unsigned), `bool`, `float` and `double`

---

1. Support `enum`, `std::array`, `std::string` and `std::vector`