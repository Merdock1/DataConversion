# Platform documentation (Arduino, PlatformIO, ESP-IDF, STM32)

Official references for the toolchains this library targets, with what this
repository takes from each one.

**There are no PDFs here on purpose.** These projects publish their
documentation as HTML, and the only large PDFs are vendor datasheets and
reference manuals (tens of MB), which are linked rather than vendored.

## Arduino — library specification

- [Library specification (1.5 format, rev. 2.2)](https://arduino.github.io/arduino-cli/1.6/library-specification/)

What the specification says, and what this repository does:

| Requirement | What this repo does |
| --- | --- |
| `library.properties` in the root, `version` semver | Yes, `1.4.2` |
| `category` must be one of the allowed values | `Data Processing`, which is in the list |
| Sources in `src/`, compiled recursively | `src/DataConversion.{h,cpp}` |
| Examples in `examples/`, lowercase exactly | `examples/<Name>/<Name>.ino` |
| `keywords.txt` in the root, tab separated: `KEYWORD1` datatypes, `KEYWORD2` functions, `LITERAL1` constants | Class as `KEYWORD1`, methods as `KEYWORD2` |
| `extras/` for documentation bundled with the library | **We use `docs/` instead**, see below |

The specification defines an **`extras/`** folder for "documentation or other
items to be bundled with the library", ignored by the Arduino software, and it
warns that *"putting a 20MB PDF in a library that weights a few kilobytes may
not be such a good idea"*. This repository uses `docs/` because GitHub renders
it and PlatformIO ignores it; both folders are invisible to the Arduino IDE.
Note that `docs/adjuntos/` already holds ~6.4 MB of PDFs, so the warning now
applies: the `.zip` distributed from GitHub carries them.

## PlatformIO

- [Dependency Management](https://docs.platformio.org/en/latest/librarymanager/dependencies.html)
- [`lib_deps` option](https://docs.platformio.org/en/latest/projectconf/sections/env/options/library/lib_deps.html)

The documented forms are `owner/name @ ^6.19.4`, `me-no-dev/AsyncTCP @ 1.1.1`
and `https://github.com/username/HelloWorld.git#v2.13`. Their "bad practice"
list is exactly what this repository used to do: a bare URL without a tag.

Pinned, which is the recommended form:

```ini
lib_deps = https://github.com/Merdock1/DataConversion.git#v1.6.1
```

The test configuration (`platformio.ini`) relies on `test_dir`, `test_build_src`
and the `native`, `esp32`, `esp8266` and `uno` environments.

## ESP-IDF

- [Arduino as an ESP-IDF component](https://docs.espressif.com/projects/arduino-esp32/en/latest/esp-idf_component.html)
- [ESP-IDF build system (CMake)](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-guides/build-system.html)

The guide explains how to add a **local library** as a component: clone it into
`components/` and create a `CMakeLists.txt` in the library folder with
`idf_component_register(...)`.

This library does not include `Arduino.h` and uses no Arduino API, so the
component does **not** need `REQUIRES arduino-esp32`:

```bash
cd <your-esp-idf-project>
git clone https://github.com/Merdock1/DataConversion.git components/DataConversion
idf.py build
```

The [`CMakeLists.txt`](../../../CMakeLists.txt) at the repository root is that
component definition. It also works alongside the Arduino component
(`idf.py add-dependency "espressif/arduino-esp32^4.0.0"`), because then
`Arduino.h` exists for the rest of your code while this library keeps using
only `<stdint.h>` and `<string.h>`.

## STM32

- [STM32duino — Arduino core for STM32](https://github.com/stm32duino/Arduino_Core_STM32)
- [STM32duino wiki](https://github.com/stm32duino/Arduino_Core_STM32/wiki)

There is no official PDF; the core is documented on its wiki. In this
repository the STM32 support was verified by compiling the library with
`arm-none-eabi-g++` for **Cortex-M0** and **Cortex-M4**, not by running it on
hardware.

## What is not included, and why

| Document | Why |
| --- | --- |
| ESP32 datasheet and Technical Reference Manual | Tens of MB; better linked from Espressif |
| STM32 reference manuals (RM0090 and family) | Dozens of MB each; link them |
| PlatformIO / ESP-IDF / Arduino docs | HTML only, no official PDF |
| Rapid Scada manual | The source code we quote is more precise than its manual |
