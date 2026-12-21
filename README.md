# loconet-c

loconet-c reads and writes LocoNet in portable C99. It splits the received byte stream into
packets, checks checksums, encodes and decodes messages, and follows the bus access rules of
the LocoNet Personal Use Edition 1.0 specification. Throttles, slot tables, sensor caches and
other device roles belong in applications.

The API reference for the latest release is at
[benmusson.github.io/loconet-c](https://benmusson.github.io/loconet-c/).

The library never allocates memory or calls the operating system, and every object is a
struct you own. It is one header and one source file, `src/loconet.h` and `src/loconet.c`.
Hardware access comes from a port; the ESP32 port is
[loconet-esp32](https://github.com/benmusson/loconet-esp32).

Versions before 1.0 may change the API in any release. CHANGELOG.md lists each change.

## Installing

ESP-IDF: add it to the project's `idf_component.yml`.

```yaml
dependencies:
  loconet-c:
    git: https://github.com/benmusson/loconet-c.git
    version: v0.2.0
```

Arduino IDE: until loconet-c is in the Library Manager, download the source zip from the
[release](https://github.com/benmusson/loconet-c/releases) and add it with Sketch > Include
Library > Add .ZIP Library. It builds on any architecture. On an Arduino Uno a `LocoNet` takes
about 1.5 KB of the 2 KB of RAM.

PlatformIO: add it to `lib_deps` in `platformio.ini`.

```ini
lib_deps = https://github.com/benmusson/loconet-c.git#v0.2.0
```

CMake: add the repository as a subdirectory and link the `loconet` target.

```cmake
add_subdirectory(loconet-c)
target_link_libraries(app PRIVATE loconet)
```

Anything else: copy `src/loconet.h` and `src/loconet.c` into the project.

## Using it

An application sets up a `LocoNet` with its callbacks, attaches a board's port, and sends
messages built by the encoders:

```c
static void on_message(void *ctx, const LocoNetMessageRaw *message) {
    LocoNetMessageInputReport report;
    if (loconet_message_input_report_decode(message, &report)) {
        printf("input %u %s\n", report.address, report.state == LOCONET_INPUT_STATE_ON ? "on" : "off");
    }
}

static LocoNet loconet;
loconet_init(&loconet, &(LocoNetConfig){.on_message = on_message});
loconet_port_attach(&loconet, &port);

LocoNetMessageRaw message;
loconet_message_power_on_encode(&message);
loconet_send(&loconet, &message);
```

`loconet_send` never blocks. It queues the message, and `on_transmitted`, if set, reports what
happened on the bus. The port calls `loconet_port_byte`, `loconet_port_line_active`,
`loconet_port_break` and `loconet_port_wake` from one task, and the callbacks run on that task.

## Examples

Both are plain C99 with `printf` and build with the tests.

- `examples/virtual_bus` connects three nodes to a simulated bus. One throws a switch and the others receive
  it; then two send at the same moment, collide, back off and both get through. `virtual_bus.c` is a complete
  port in about 150 lines, a starting point for writing one for your hardware.
- `examples/decode` decodes the hex bytes it is given, such as `loconet_decode B0 06 10 59`, and with none,
  a built-in set of samples.

## Building the tests

```sh
cmake -B build -DLOCONET_SANITIZE=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Warnings are errors when the library is built on its own. Set `LOCONET_STRICT=OFF` to relax
that.

## Formatting

`.clang-format` holds the code style, and CI fails when a C file doesn't match it. CI uses
clang-format 21.1.8; other versions can format the same code differently.

```sh
pip install clang-format==21.1.8
git ls-files '*.c' '*.h' | xargs clang-format -i
```

## Documentation

The API reference comes from the Doxygen comments in `src/loconet.h`. CI builds it on every push
and fails on a documentation error, and each release tag publishes it to GitHub Pages. To build
it locally:

```sh
mkdir -p build
doxygen Doxyfile
```

The pages are in `build/docs/html`.

## Licence

GPL-3.0-or-later. See [LICENSE](LICENSE).

LocoNet is a registered trademark of Digitrax Inc. This library is an independent
implementation, not affiliated with or endorsed by Digitrax. Using LocoNet in a commercial
product may require a licence from Digitrax, which this library does not grant.
