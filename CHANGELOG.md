# Changelog

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and
the versioning follows [SemVer](https://semver.org/).

Versions 1.1.0 and 1.2.0 were developed with the collaboration of
**DeepSeek Harness** (DeepSeek V4.1 Flash, reasoning effort: High).

## [1.7.2] - 2026-11-29

Revision of v1.7.1: the seven findings A1–A7 of the external audit, closed.

### Fixed

- `scripts/sim/rmw_master.cpp` validated the responses half-way: `transact()`
  read `response[1]` to format a Modbus exception without checking that two
  bytes had arrived, `readHolding()` looked at the function code before the
  length, and FC 06 / FC 16 only checked the function code, not the echoed
  address and value or count. Truncated or mismatched responses are now
  rejected instead of being read past the received bytes or trusted blindly.
- The native test binary now returns the number of failures as its exit code:
  `runAllTests()` returns `UNITY_END()` and `main()` returns it. A failing
  assertion used to end with status 0, which hid failures from anything
  running `./.pio/build/native/program`.
- `scripts/sim/run_sim.sh` and `scripts/build_examples.sh` create their log
  files with `mktemp` and delete them in the `EXIT` trap. Two runs at the same
  time no longer share `/tmp/dataconv_*.log`, and the files are not left behind.

### Changed

- CI: the Windows job no longer only compiles the library. It fetches Unity at
  the version PlatformIO resolves (v2.6.1), compiles the whole suite with the
  MSVC compiler and `/W4`, and runs it; the job fails on the first failing
  assertion. `/WX` is still off, so the remaining MSVC warnings are visible
  before they become errors.
- CI: the STM32 (Cortex-M4) step now uses the same strictness as the host step:
  `-Wconversion -Wsign-conversion -Wshadow -Werror`.

### Documented

- `splitDoubleToUint16()` no longer claims to fill "only parts 3 and 4": with
  `CDAB` or `DCBA`, which reverse the registers, the value lands in parts 1
  and 2. Fixed in both READMEs and in `docs/en|es/modbus/data-types`.
- The byte order inside a register is only left untouched with `ABCD` and
  `CDAB`; `BADC` and `DCBA` do reverse those bytes, on request, for devices
  that depart from the standard.
- The numeric range table no longer lists the smallest positive normal value as
  the minimum of `float` and `double`: it shows `-3.40e+38` and `-1.79e+308`,
  and the smallest normal magnitudes (`1.18e-38` and `2.23e-308`) are now a
  note below the table.
- The 64-bit row of the type table states why AVR needs two words: there
  `double` is 4 bytes, the same as `float`.

## [1.7.1] - 2026-11-28

### Added

- `CMakeLists.txt` can now configure the repository directly
  (`cmake -S . -B build`): `cmake_minimum_required()` and `project()` live
  inside the non ESP-IDF branch, so the ESP-IDF component is untouched. It also
  exports the `DataConversion::DataConversion` alias.
- New `ArrayOverloads` example: the three shapes of the same conversion (by
  reference, with an `Order`, with an array) and a 64-bit round trip. Runs on
  any board, Arduino Uno included.

### Fixed

- `README.md` said "17 unit tests" in the command example; the suite has 42.
- `scripts/sim/rmw_master.cpp`: the five `readHolding()` calls are now checked
  like the writes, so a communication failure is reported as such instead of
  showing up as a wrong value.
- Two sign-conversion warnings in `src/DataConversion.cpp`
  (`splitUint16ToBools` and `readBit`), found by enabling `-Wconversion`.
- `uno-sim`: `stdbuf -oL` in front of `simavr`. A simavr that buffers its output
  leaves PlatformIO waiting forever, because the test firmware never returns
  from `loop()`.
- `test_double_special_values` no longer reports a bare pass on AVR: the body is
  compiled only when `DBL_MANT_DIG == 53` and the AVR case is reported as
  ignored.
- `test_array_null_pointers` now covers the six `split` functions, not two.

### Changed

- CI: the library is compiled with `-Werror -Wconversion -Wsign-conversion` in
  C++11 and C++17; the `avr-sim` job has a cache and `timeout-minutes`; a new
  Windows job compiles with MSVC and `/W4`; every job uses its own cache key.
- The Doxygen comments of `src/DataConversion.h`, the comments of
  `src/DataConversion.cpp` and those of `CMakeLists.txt` are now in English.
  The Spanish documentation stays in `README_es.md` and `docs/es/`.
- **Behaviour change on unsupported platforms:** the library now checks at
  compile time that `float` and `double` are IEEE 754 (`<float.h>`). A platform
  with another representation used to compile and now fails with a clear
  message instead of producing wrong registers at runtime.

### Documented

- `README.md` and `README_es.md` brought back in line with the code: `Order`,
  the array overloads, the `size_t` return of `splitStringToUint16`, the boards
  each example needs and the example count.
- The ASCII note is no longer self-contradictory: the Modbus specification does
  not define how text is packed into registers, the library puts the first
  character in the high byte (`"AB"` becomes `0x4142`) and some devices do the
  opposite.
- The type table now states that the types of more than 16 bits (UINT32, INT64,
  DATETIME...) are manufacturer convention, not part of the standard.

### Tests

- New `double` NaN and infinity cases (42 in total, 41 on a board).

## [1.7.0] - 2026-11-28

### Added

- **Array overloads** for every 32 and 64-bit conversion: they take or fill a
  `uint16_t words[]`, which is the shape Modbus stacks hand over, with the
  `Order` argument defaulting to `ABCD`. A null pointer is ignored (merge
  returns 0), so a missing buffer cannot crash the device.
- 3 new tests (41 in total, 40 on a board).

## [1.6.1] - 2026-11-28

### Added

- `[env:uno-sim]`: runs the test suite on a simulated AVR with simavr
  (`pio test -e uno-sim --without-uploading`). CI installs `simavr` and runs it
  on every push.

### Tests

- This closes the gap from the unified report: the AVR branch of
  `test_double_avr_layout`, which checks that on AVR the data lives in parts 3
  and 4, now executes. 37 cases pass on AVR as well as on the PC.

## [1.6.0] - 2026-11-28

### Added

- `CMakeLists.txt` now also defines a plain CMake target when it is not built by
  ESP-IDF (`if(ESP_PLATFORM)` / `else()` with `add_library`), so the library can
  be used with `add_subdirectory()` in any CMake project.
- `DataConversion() = delete`, so the class cannot be instantiated.

### Fixed

- A Python bytecode file (`scripts/sim/__pycache__/*.pyc`) had been committed.
  It is removed from the tree and `__pycache__/` and `*.pyc` are now ignored.
- `scripts/sim/rmw_master.cpp`: bounds for the Modbus limits (PDU of 253 bytes,
  125 registers on FC 03, 123 on FC 16), validation of the transaction id and
  protocol id of the response, socket closed when the connection fails, and the
  16-state assertion now compares the unpacked array instead of comparing a
  value with itself.
- `scripts/sim/modbus_slave.py`: exact PDU lengths, MBAP length bounded to
  254, and a socket timeout, so a mute client no longer blocks the slave.
- CI: PlatformIO is pinned to `6.2.0` and both jobs share the same cache key.

### Changed

- The `#if __cplusplus >= 201103L` guard around the `static_assert`s is gone:
  the header already requires C++11.

### Tests

- 7 new cases (38 in total, 37 on a board): NaN and infinities, register order
  for `int32`, `int64`, `float` and `double`, the 16-state limit, a regression
  for strings longer than 65535 characters, and a `size_t` that was narrowed.

## [1.5.2] - 2026-11-28

### Fixed

- `splitStringToUint16()` used a `uint16_t` counter, which wrapped past 65535
  characters and returned a wrong count. The counter and the return type are
  now `size_t`.
- `modbus_slave.py`: an FC 16 request whose payload was shorter than
  `byte_count` raised `struct.error`; it now answers exception 03.
- `doubleToBits()`/`bitsToDouble()`: a compiler that does not define
  `__SIZEOF_DOUBLE__` (MSVC) hit a `static_assert`. There is now a safe
  fallback that decides with `sizeof(double)`, with correctly sized copies in
  both branches.
- CI: the examples step said "11 examples"; there are 13.

### Changed

- CI declares `permissions: contents: read`.
- `scripts/build_examples.sh` pins modbus-esp8266 to tag `4.1.0` instead of
  following the default branch.

### Security

- The audit found real WiFi credentials in the 2023 history (commits
  `545f477`, `8636683`, `23fd7e3`, `7ba6354`, in `include/*.cpp` and the README
  of that time). The working tree only had placeholders.
- On 2026-11-28 the history was rewritten with `git filter-repo` and force
  pushed: those strings are no longer in any commit reachable from `main` or
  from the tags, and the credentials involved are no longer in use.
  **Every commit SHA changed** at that point, so hashes mentioned in notes
  written before the rewrite no longer resolve.
- What remains on GitHub is `refs/pull/1/head`, which still points to the old
  branch tip. A normal `git clone` does not fetch it; deleting PR #1 or asking
  GitHub Support for a purge would remove it.

## [1.5.1] - 2026-11-28

### Fixed

- `splitDoubleToUint16()` documentation: on AVR only two of the four parts carry
  data, but which two depends on the order — parts 3 and 4 with `ABCD`/`BADC`,
  parts 1 and 2 with `CDAB`/`DCBA`.
- `doubleToBits()`/`bitsToDouble()`: the 32/64-bit choice is made at compile
  time with `__SIZEOF_DOUBLE__`. The discarded branch used to copy
  `sizeof(double)` bytes into a `uint32_t`, which would overflow if it ever ran.
- `ReadModifyWrite` example: it checks the value returned by `readHreg()` and
  `writeHreg()` (0 means the request was rejected) and has its own reply
  timeout, so it can no longer wait forever.
- `modbus_slave.py`: an out-of-range quantity now answers exception 03
  (illegal data value) instead of 02, and short frames no longer raise a Python
  exception.
- `test/README` said 24 tests; there are 31.
- `keywords.txt`: added `Order` (`KEYWORD1`) and `ABCD`/`CDAB`/`BADC`/`DCBA`
  (`LITERAL1`) so the Arduino IDE highlights them.

### Documented

- FC 22 *Mask Write Register* as the atomic alternative to read-modify-write,
  with the masks to set and clear a bit, in both languages.

## [1.5.0] - 2026-11-28

### Added

- ESP-IDF support: a root `CMakeLists.txt` registers the library as a native
  component. Since it no longer uses any Arduino API, it needs no
  `REQUIRES arduino-esp32`, so it can be dropped into `components/` of a plain
  ESP-IDF project.
- Official Modbus specifications in `docs/adjuntos/modbus/`, with the EULA that
  their licence requires.
- Platform references in `docs/adjuntos/plataformas/`: the Arduino library
  specification (and the `extras/` convention), PlatformIO `lib_deps` pinning,
  ESP-IDF components and STM32.
- The whole documentation set is bilingual: `X.md` in English, `X.es.md` in
  Spanish.

### Documented

- Audit against the official PDFs, which corrected three of our own statements:
  data encoding is **§4.2** (not §4.3), the quote is `‘big-Endian’`, and two
  documents carry stale PDF metadata dates.

### Changed

- RELEASE: nothing in the API changed; this is backwards compatible with 1.4.x.

## [1.4.2] - 2026-11-28

### Added

- `scripts/sim/`: integration test with a Modbus TCP slave written in Python
  (`modbus_slave.py`, no dependencies) and a C++ master built with g++
  (`rmw_master.cpp`) that links the library and checks the real frames.
- `run_sim.sh` and a CI job that runs the simulation on every push.

### Documented

- Integration test section in both READMEs: what it checks and how to run it.

## [1.4.1] - 2026-11-28

### Added

- `ReadModifyWrite` example: a Modbus TCP master that reads a register from a
  remote device, changes one of its 16 states and writes the whole word back
  (FC 03 + FC 06), with a state machine that does not stack requests.

### Documented

- **Read, modify, write** recommendation: Modbus cannot write a single bit of a
  holding register, so changing one state requires reading the whole register,
  modifying it in memory and writing it back. It explains why writing without
  reading loses changes and why each register should have a single owner.

## [1.4.0] - 2026-11-28

### Added

- `mergeBoolsToUint16()` and `splitUint16ToBools()`: pack and extract up to 16
  one-bit states in the same holding register (bit 0 = first state). This is the
  pattern of many devices that keep alarms and states in a HR instead of using
  coils.
- `BitStatesInRegister` example: 16 states inside one HR, edited bit by bit and
  packed at once. Runs on any board, including an Arduino Uno.
- 4 new tests (31 total).

### Documented

- "1 bit inside a holding register" section in both READMEs, with the two shapes
  of the pattern: one state per register (0/1) and 16 packed states.

## [1.3.0] - 2026-11-28

### Added

- `splitStringToUint16()` and `mergeUint16ToString()`: pack and recover ASCII
  strings with two characters per register, the first one in the high byte.
  With this the library covers 1, 8, 16, 32 and 64 bits and text: any value that
  can travel in holding registers and come back.
- Audit section against the *MODBUS Application Protocol Specification V1.1b3*
  in the README (English and Spanish).

### Documented

- The difference between a coil (FC 01/05/15, packed 8 per byte) and a boolean
  inside a holding register: the library's `bool` helpers are for the latter.
- Specification request limits: FC 03 up to 125 registers, FC 16 up to 123.
- What the specification defines (byte order, register size) and what it does
  not (32/64-bit types, DATETIME, BCD).
- `README_es.md` rewritten in full, with parity with the English README.

## [1.2.0] - 2026-11-28

### Added

- `DataConversion::Order` with the four register orders used in Modbus (`ABCD`,
  `CDAB`, `BADC`, `DCBA`) and overloads for every 32 and 64-bit conversion.
  `ABCD` remains the default, so existing code is unchanged.
- `mergeBoolToUint16()` and `splitUint16ToBool()` for 1-bit values
  (coils/booleans), completing the 1, 8, 16, 32 and 64-bit coverage.
- Equivalence table between `Order` and the `byteOrder` field of the Rapid Scada
  Modbus driver, with the Rapid Scada algorithm reproduced in the tests.

### Documented

- Modbus transport model: the 16-bit register is big-endian by protocol; the
  library only chooses the order of the registers.
- Type table by size (1, 8, 16, 32 and 64 bits) and supported platforms (AVR,
  ESP8266, ESP32, STM32 and PC).
- References reviewed: the Schneider Electric link (403) was replaced by the
  official Modbus specification and by the Rapid Scada source code.
- Outdated example comments ("these functions are redundant", "used in
  bitRead/bitWrite").
- `test/README` describes the 24 actual tests instead of the PlatformIO
  template text. `include/` and `lib/` were removed: they only held template
  READMEs and are not used by an Arduino library.

## [1.1.0] - 2026-11-28

### Fixed

- **Critical:** `splitDoubleToUint16()` read 8 bytes from a 4-byte `double` on
  AVR (out-of-bounds read). It now copies only `sizeof(double)`.
- `mergeUint16ToInt32()` and `mergeUint16ToInt64()` shifted signed values:
  undefined behaviour when bit 31/63 changed.
- `setBit()`, `clearBit()` and `toggleBit()` used `1 << 15` with a 16-bit `int`
  on AVR: undefined behaviour.
- `float` and `double` were converted with `reinterpret_cast` and `union`,
  violating strict aliasing; they now use `memcpy`.

### Changed

- The library no longer depends on `Arduino.h`: it compiles as standard C++.
- Layout moved to the Arduino 1.5 library specification
  (`library.properties`, `keywords.txt` and `examples/` at the root). The `.zip`
  now installs correctly.
- `keywords.txt`: the class is `KEYWORD1` and the methods are `KEYWORD2`.
- `platformio.ini` aimed at `pio test` (a library has no `main()`, which is why
  `pio run` failed to link).

### Added

- `doubleBytes()` to query the size of `double` at runtime.
- 24 Unity tests, runnable on the host with UBSan and ASan.
- `scripts/build_examples.sh` and CI that compiles AVR, ESP8266, ESP32, STM32
  and the 11 examples.
- README and README_es fixed: example 3 (`setBit` on a bit that was already on),
  the boards each example needs and the `double` case on AVR.

## [1.0.0]

- Initial version: 8, 16, 32 and 64-bit conversions and bit manipulation.
