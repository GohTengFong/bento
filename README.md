<p align="center">
  <img src="assets/bento-mascot.svg" alt="The bento mascot, a smiling lunch box" width="300">
</p>

<p align="center">
  <b>Declare a struct. Get its bytes.</b><br>
  A header-only C++26 library that converts between structs and binary data.
</p>

> **Early version:** the byte layout may still change, so do not rely on it for long-term storage yet.

The struct is the only description of the format you write. There are no macros, no schema files and no `serialize()` functions, because bento reads your struct with C++26 reflection.

## Why bento

Most serialization libraries choose the byte format for you. With bento, **you** describe the format, so you can read and write layouts that someone else designed:

- **Byte order** is set per struct
- **Length sizes** are set per field
- **No hidden padding**: fields are written in the order you declare them
- **Malformed input is an error**, never a read past the end of the buffer
- **Mistakes are caught early**: unsupported types don't compile
- **Your own classes work too**, with a small recipe

## Requirements

- GCC 16 or newer, with `-std=c++26 -freflection`
- CMake 3.25 or newer

GCC's support for reflection is still experimental.

## Getting started

Copy bento into your project, then add it to your `CMakeLists.txt`:

```cmake
add_subdirectory(bento)
target_link_libraries(your_app PRIVATE bento::bento)
```

bento adds the compiler flags it needs. Tests default to on for standalone builds and off for subprojects. Set `BENTO_BUILD_TESTS` to override this.

## Documentation

- [Basic usage](docs/basic-usage.md): packing, unpacking and supported types
- [Annotations](docs/annotations.md): byte order, length size and padding
- [Handle several message types](docs/messages.md): detect which message arrived and unpack it
- [Use your own classes](docs/custom-classes.md): write a recipe for a class
- [Errors](docs/errors.md): what each error means
- [Performance](docs/performance.md): how bento copies data quickly

## Running the tests

```bash
cmake -B build -DCMAKE_CXX_COMPILER=g++-16
cmake --build build
ctest --test-dir build --output-on-failure
```

## Roadmap

- More ways to read: lazy reading and no-copy reading
- Performance work
- Benchmarking

## License

bento is available under the [MIT License](LICENSE).
