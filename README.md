# loconet-c

A portable C99 implementation of the LocoNet wire format and transport.

The library turns LocoNet bytes into typed messages, and gets those bytes on and off the bus
correctly. Device roles such as throttles, slot tables and sensor caches are left to
applications.

- No allocation, no operating system calls. Every object is a struct the caller owns.
- One header and one source file: `loconet.h` and `loconet.c`.
- Hardware access comes from a port. The ESP32 port lives in
  [loconet-esp32](https://github.com/benmusson/loconet-esp32).

The library is under development and has no stable API yet.

## Using it

Copy `loconet.h` and `loconet.c` into your project, or add this repository as a CMake
subdirectory and link the `loconet` target:

```cmake
add_subdirectory(loconet-c)
target_link_libraries(app PRIVATE loconet)
```

When `ESP_PLATFORM` is set, `CMakeLists.txt` registers the library as an ESP-IDF component.

## Building the tests

```sh
cmake -B build -DLOCONET_SANITIZE=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Warnings are errors when the library is built on its own. Set `LOCONET_STRICT=OFF` to relax
that.

## Licence

GPL-3.0-or-later. See [LICENSE](LICENSE).

LocoNet is a registered trademark of Digitrax Inc. This library is an independent
implementation, not affiliated with or endorsed by Digitrax. Using LocoNet in a commercial
product may require a licence from Digitrax, which this library does not grant.
