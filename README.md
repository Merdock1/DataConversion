# DataConversion Library

[![CI](https://github.com/Merdock1/DataConversion/actions/workflows/ci.yml/badge.svg)](https://github.com/Merdock1/DataConversion/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

## Documentation

Extended guides are in [`docs/`](docs/README.md): [the Modbus protocol](docs/en/modbus/protocol.md) · [data types](docs/en/modbus/data-types.md) · [register order](docs/en/modbus/register-order.md) · [Rapid Scada](docs/en/modbus/rapidscada.md). Technical attachments (datasheets, manuals, PDFs) go in [`docs/adjuntos/`](docs/adjuntos/README.md).

## Overview

Utility for working with different data types in 16-bit packages. Each holding register works with 16-bit words.

This library provides functions to convert standard C++ data types to and from arrays of `uint16_t` (16-bit words). This is particularly useful for communication protocols like Modbus, where data is often exchanged in 16-bit registers. The library helps in packing larger data types (like 32-bit integers or floats) into multiple 16-bit words and unpacking them back.

## Features

*   Supports conversion for various data types:
    *   `int8_t`
    *   `uint8_t`
    *   `int16_t` (implied, as `uint16_t` is the base)
    *   `uint16_t` (base unit)
    *   `int32_t`
    *   `uint32_t`
    *   `float` (32-bit floating point)
    *   `int64_t`
    *   `uint64_t`
    *   `double` (64-bit floating point; 4 bytes on AVR, see below)
*   Provides bit manipulation functions for `uint16_t` data:
    *   `setBit(data, bitPosition)`: Sets a specific bit.
    *   `clearBit(data, bitPosition)`: Clears a specific bit.
    *   `readBit(data, bitPosition)`: Reads the state of a specific bit.
    *   `toggleBit(data, bitPosition)`: Toggles a specific bit.

## Data Types Covered

| Size | Types | Registers | Functions |
| --- | --- | --- | --- |
| 1 bit | `bool` inside a **holding register**: one state per register (0/1) or **16 states packed** in one register | part of one register | `mergeBoolToUint16`, `splitUint16ToBool`, `mergeBoolsToUint16`, `splitUint16ToBools`, `setBit`, `clearBit`, `readBit`, `toggleBit` |
| 8 bit | `uint8_t`, `int8_t` | 1 (two bytes packed) | `mergeUint8ToUint16`, `splitUint16ToUint8`, `mergeInt8ToUint16`, `splitUint16ToInt8` |
| 16 bit | `uint16_t`, `int16_t` | 1 | native type, plus the bit helpers |
| 32 bit | `uint32_t`, `int32_t`, `float` | 2 | `split`/`merge`, with and without `Order` |
| 64 bit | `uint64_t`, `int64_t`, `double` | 4 | `split`/`merge`, with and without `Order` |
| string | ASCII text | ceil(chars/2) | `splitStringToUint16`, `mergeUint16ToString` |

### 1 bit inside a holding register

Many devices keep their binary signals in holding registers instead of coils: alarms, valve positions, limits, running/paused flags. The library supports both shapes of that pattern.

**One state per register** (the register holds `0x0000` or `0x0001`):

```cpp
uint16_t hr = DataConversion::mergeBoolToUint16(true);   // 0x0001
bool on = DataConversion::splitUint16ToBool(hr);         // true
```

**Sixteen states packed in one register**, bit 0 = first state, bit 15 = last:

```cpp
bool states[16] = {true, false, true, true};                   // only 4 are used
uint16_t hr = DataConversion::mergeBoolsToUint16(states, 4);   // 0x000D

bool read[16];
DataConversion::splitUint16ToBools(hr, read, 16);              // read[0] = true, read[1] = false

hr = DataConversion::setBit(hr, 7);    // raise one state
hr = DataConversion::clearBit(hr, 7);  // acknowledge it
```

### Read, modify, write

Modbus has no function that writes a single bit of a holding register: a HR is always written as a whole 16-bit word. So the only safe way to change one of the 16 states, or one field of a 32/64-bit value, is:

1. **Read** the register (FC 03).
2. **Modify** the copy in memory with `setBit()`, `clearBit()` or `toggleBit()`.
3. **Write** the whole register back (FC 06 or FC 16).

```cpp
uint16_t hr = readHoldingRegister(REG);   // 1) read the whole word
hr = DataConversion::setBit(hr, 3);       // 2) change only one state
writeHoldingRegister(REG, hr);            // 3) write the whole word back
```

Writing without reading first loses every state that changed in the meantime. And if two devices write the same register, one silently overwrites the other. The practical rule is: **each register has a single owner** — either the device publishes its states and the master only reads, or the master writes commands and the device only reads.

`examples/ReadModifyWrite` is a complete Modbus TCP master that performs the three steps against a remote device.

See `examples/BitStatesInRegister` for a complete sketch that runs on any board.

## Modbus Data Representation

In Modbus register tables, the following data types commonly appear:

| Name     | Description                              | Range                                                   |
| -------- | ---------------------------------------- | ------------------------------------------------------- |
| UINT     | Unsigned 16-bit integer (1 register)   | 0...65535                                               |
| INT      | Signed 16-bit integer (1 register)     | -32768...+32767                                         |
| UINT32   | Unsigned 32-bit integer (2 registers)  | 0...4,294,967,295                                       |
| INT32    | Signed 32-bit integer (2 registers)    | -2,147,483,648...+2,147,483,647                         |
| INT64    | Signed 64-bit integer (4 registers)    | -9,223,372,036,854,775,808...9,223,372,036,854,775,807  |
| Float32  | 32-bit floating point value (2 registers) | -3.4028E+38...+3.4028E+38                               |
| ASCII    | 8-bit alphanumeric character           | ASCII character table                                   |
| BITMAP   | 16-bit field (1 word)                  | –                                                       |
| DATETIME | See below                                | –                                                       |
Table 1: Modbus Data Types

> The types of more than 16 bits in this table (UINT32, INT64, DATETIME…) are
> the usual manufacturer convention, not part of the Modbus specification: the
> standard defines 16-bit registers and function codes, nothing else.

**NOTE:**

*   `Float32` Data type: single-precision float with a sign bit, 8-bit exponent, 23-bit mantissa (positive and negative normalized real).
*   **Modbus does not define how text is packed into registers.** This library
    puts two characters per register with the **first one in the high byte**:
    `"AB"` becomes `0x4142`, and the tests check it. Some devices use the
    opposite convention; in that case swap the two bytes of every register (the
    `Order` enum does not apply to strings).
*   All registers (16-bit or 2 bytes) are typically transmitted with Big Endian encoding for the bytes within the word:
    *   The most significant byte is transmitted first.
    *   The least significant byte is transmitted second.
*   32-bit variables stored in two 16-bit words (e.g., consumption meters) are in Big Endian word order:
    *   The most significant word is transmitted first, then the least significant word.
*   64-bit variables stored in four 16-bit words (e.g., dates) are in Big Endian word order:
    *   The most significant word is transmitted first, and so on.

**Endianness Clarification:**

This library implements **Big Endian word order** (`Order::ABCD`, the default) for multi-register values. The order of the registers is a manufacturer convention and can be changed with `DataConversion::Order` (`CDAB`, `BADC`, `DCBA`). This means that for data types like `uint32_t`, `float`, `int64_t`, etc., which are split into multiple `uint16_t` words, the library arranges these words such that the Most Significant Word (MSW) comes first in the resulting array.

For example, when splitting a `uint32_t` into two `uint16_t`s, `word[0]` will be the MSW and `word[1]` will be the Least Significant Word (LSW). Similarly, when merging, `word[0]` is expected to be the MSW.

It is crucial to understand that this library **assumes the underlying Modbus communication stack handles the transmission of each individual 16-bit word in Big Endian byte order** (Most Significant Byte first). Microcontrollers like Arduino and ESP32 are typically Little Endian. This means that while the library correctly orders the *words*, the byte order *within each word* must be managed by the Modbus stack (e.g., by swapping bytes before transmission if the stack doesn't do it automatically on Little Endian systems). Most Modbus libraries for Arduino/ESP32 handle this byte swap automatically.

### Choosing the register order (`Order`)

The Modbus specification fixes one thing: **a holding register is a 16-bit big-endian word**, most significant byte first. This library leaves the byte order inside a register untouched for `Order::ABCD` (default) and `CDAB`, because that belongs to the transport; `BADC` and `DCBA` reverse those bytes on purpose, for devices that deviate from the standard. What the specification does *not* fix is **the order of the registers** that make up a 32-bit or 64-bit value, and that is exactly what `DataConversion::Order` selects:

| Order | Registers sent | Typical use |
| --- | --- | --- |
| `ABCD` (default) | MSW, LSW | standard "big-endian" convention |
| `CDAB` | LSW, MSW | devices that reverse the words |
| `BADC` | bytes swapped inside each register | devices that reverse the bytes |
| `DCBA` | LSW byte-swapped, MSW byte-swapped | full little-endian |

Example with `0x12345678`:

| Order | Register 0 | Register 1 |
| --- | --- | --- |
| `ABCD` | `0x1234` | `0x5678` |
| `CDAB` | `0x5678` | `0x1234` |
| `BADC` | `0x3412` | `0x7856` |
| `DCBA` | `0x7856` | `0x3412` |

Only the 32-bit and 64-bit conversions have an overload that takes `Order`. A 16-bit value occupies a single register, so the order does not apply.

### Rapid Scada compatibility

The Rapid Scada Modbus driver reads the registers into a byte array, applies a configurable byte permutation (`ByteOrder`) and then converts the buffer with `BitConverter`, which is **little-endian** on the server. Because of that, a device using the default `ABCD` layout has to be configured in Rapid Scada with a byte order that reverses the bytes:

| Value size | Layout | Rapid Scada `byteOrder` |
| --- | --- | --- |
| 2 bytes (16-bit) | any | `10` |
| 4 bytes (32-bit) | `ABCD` | `3210` |
| 4 bytes (32-bit) | `CDAB` | `1032` |
| 4 bytes (32-bit) | `BADC` | `2301` |
| 4 bytes (32-bit) | `DCBA` | `0123` |
| 8 bytes (64-bit) | `ABCD` | `76543210` |
| 8 bytes (64-bit) | `CDAB` | `10325476` |
| 8 bytes (64-bit) | `BADC` | `67452301` |
| 8 bytes (64-bit) | `DCBA` | `01234567` |

Note that even a plain 16-bit register needs `10` in Rapid Scada, because its converter is little-endian. That is a setting on the server, not a change in the device.

The test suite reproduces Rapid Scada's algorithm (`test_rapidscada_compatibility_32bit` and `_64bit`) and asserts that every documented combination returns the original value.

Let's start with the explanation.

There is no defined standard for storing values greater than 16 bits in Modbus registers, but there is a convention. Here is a graphical explanation of how 32-bit registers are normally stored in 2 16-bit registers.

![Figure 1: Modbus 32-bit register storage](resource/figura1.png)

Figure 1.

**Sources and references:**

*   [Modbus Organization — protocol specifications](https://modbus.org/ "Modbus Application Protocol V1.1b3"): defines the holding register as a 16-bit big-endian word. This is the norm the library follows for the bytes *inside* each register.
*   [National Instruments — The Modbus Protocol In-Depth](https://www.ni.com/en-us/innovations/white-papers/14/the-modbus-protocol-in-depth.html "What is Modbus Protocol and How Does It Work?"): register types and the word-order conventions for 32-bit values.
*   [Industruino — Split 32-bit values into 16-bit registers](https://industruino.com/blog/our-news-1/post/modbus-tips-for-industruino-26 "Modbus tips"): worked examples of the ABCD / CDAB / BADC / DCBA layouts used by `Order`.
*   [Luis Llamas — Tamaños de variables en ESP32, Arduino, Raspberry Pi, Windows y Linux](https://www.luisllamas.es/tamanos-de-variables-en-esp32-arduino-raspberry-pi-windows-y-linux/ "Tamaños de variables"): source of Table 2.
*   [Rapid Scada v6 — `ModbusUtils.ApplyByteOrder`](https://github.com/RapidScada/scada-v6/blob/master/ScadaComm/OpenDrivers/DrvModbus.Common/Protocol/ModbusUtils.cs "ApplyByteOrder"): the byte permutation applied to the registers.
*   [Rapid Scada v6 — `ElemGroup.GetElemVal`](https://github.com/RapidScada/scada-v6/blob/master/ScadaComm/OpenDrivers/DrvModbus.Common/Protocol/ElemGroup.cs "GetElemVal"): how the permuted buffer is converted with `BitConverter`.
*   [Rapid Scada documentation](https://rapidscada.org/documentation/ "Rapid Scada docs"): general configuration reference.

## Data Type Sizes and Conversions

The size of standard C++ data types can vary by platform. The following table shows typical sizes on different architectures:

| Type        | atmega328p (Arduino Uno) | esp32 | rpi 3 (ARM32) | Win x64 (MSC++) | Win x64 (G++) | Linux x64 (g++) |
| ----------- | ------------------------ | ----- | ------------- | ----------------- | ------------- | --------------- |
| bool        | 1 byte                   | 1 byte| 1 byte        | 1 byte            | 1 byte        | 1 byte          |
| char        | 1 byte                   | 1 byte| 1 byte        | 1 byte            | 1 byte        | 1 byte          |
| int         | 2 bytes                  | 4 bytes| 4 bytes        | 4 bytes            | 4 bytes        | 4 bytes          |
| long        | 4 bytes                  | 4 bytes| 4 bytes        | 4 bytes            | 4 bytes        | 8 bytes          |
| long long   | 8 bytes                  | 8 bytes| 8 bytes        | 8 bytes            | 8 bytes        | 8 bytes          |
| float       | 4 bytes                  | 4 bytes| 4 bytes        | 4 bytes            | 4 bytes        | 4 bytes          |
| double      | 4 bytes (same as float)  | 8 bytes| 8 bytes        | 8 bytes            | 8 bytes        | 8 bytes          |
| long double | 4 bytes                  | 8 bytes| 8 bytes        | 8 bytes            | 16 bytes       | 16 bytes         |
Table 2: Data type sizes (in bytes) across different platforms.

Source: [LUIS LLAMAS](https://www.luisllamas.es/tamanos-de-variables-en-esp32-arduino-raspberry-pi-windows-y-linux/ "VARIABLE SIZES IN ESP32, ARDUINO, RASPBERRY PI, WINDOWS AND LINUX")

Based on Table 2, if we convert these sizes to the number of 16-bit words required for ESP32:

| Type        | atmega328p (16-bit words) | esp32 (16-bit words) |
| ----------- | ------------------------- | -------------------- |
| bool        | 0.5                       | 0.5                  |
| char        | 0.5                       | 0.5                  |
| int         | 1                         | 2 (ESP32 int is 4 bytes) |
| long        | 2                         | 2 (ESP32 long is 4 bytes) |
| long long   | 4                         | 4                    |
| float       | 2                         | 2                    |
| double      | 2 (double is float on Uno)| 4                    |
| long double | 2                         | 4                    |
Table 3: Data types represented in number of 16-bit words.

### `double` on AVR

On AVR boards (Arduino Uno, Nano, Mega) `double` is **4 bytes**, exactly the same as `float`. This is a property of the compiler, not of this library, and it cannot be changed. Therefore:

*   `splitDoubleToUint16()` leaves the value in two of the four parts: parts 3 and 4 with `Order::ABCD` (default) or `BADC`, and parts 1 and 2 with `CDAB` or `DCBA`, which reverse the registers. The other two parts are always `0`.
*   `mergeUint16ToDouble()` reads the value from those same two parts and ignores the rest.
*   A 64-bit double produced by a PLC cannot be represented on an AVR board: you would need `float` precision or a different data type.
*   Round trips (`split` then `merge`) are lossless on every platform.

Use `DataConversion::doubleBytes()` to find out at runtime which case applies. From version 1.1.0 the library no longer reads outside the variable in this situation: the previous implementation reinterpreted a 4-byte `double` as an 8-byte integer, which was an out-of-bounds read on AVR.

**Note:** Table 3 provides a conceptual mapping. This library converts to and from individual `uint16_t` words passed **by reference**, and also through `uint16_t words[]` array overloads (see the API reference), and the number of words depends on the source type's size (e.g., a 32-bit `float` always uses two `uint16_t` words).

The library supports conversions for:
*   Reading and writing individual bits within a 16-bit word.
*   Converting `uint8_t` and `int8_t` to/from a `uint16_t` (typically packing two 8-bit values into one 16-bit word, or one 8-bit value into a 16-bit word with padding).
*   Converting `uint32_t`, `int32_t`, and `float` (32-bit) to/from two `uint16_t` words.
*   Converting `uint64_t`, `int64_t`, and `double` (64-bit) to/from four `uint16_t` words.

Min/Max values for common types:

| Description                             | Minimum Value                                | Maximum Value                                |
| --------------------------------------- | :-------------------------------------------: | :------------------------------------------: |
| 16-bit Bitfield                         | `0b0000000000000000`                          | `0b1111111111111111`                         |
| `uint16_t` (unsigned int)               | 0                                             | 65535                                        |
| `int16_t` (signed int)                  | -32768                                        | 32767                                        |
| `uint32_t` (unsigned long on ESP32)     | 0                                             | 4,294,967,295                                |
| `int32_t` (signed long on ESP32)        | -2,147,483,648                                | 2,147,483,647                                |
| `int64_t` (long long)                   | -9,223,372,036,854,775,808                    | 9,223,372,036,854,775,807                    |
| `float` (32-bit)                        | approx. -3.40e+38                             | approx. 3.40e+38                             |
| `double` (64-bit on ESP32)              | approx. -1.79e+308                            | approx. 1.79e+308                            |

The smallest positive normal values are about `1.18e-38` for `float` and `2.23e-308` for `double`. `float` keeps 7 significant digits and `double` keeps 15-16.

## Floating Point Precision

The precision of a floating-point number (float) refers to how many significant digits it can represent without loss of accuracy. In the case of single-precision floating-point numbers (float), they can accurately represent between 6 and 7 decimal digits. This means that if you try to store a number with more than 7 decimal digits in a float variable, you may lose precision, and the stored number may not be exactly equal to the original number.

It is important to note that precision refers to the total number of digits, not just the digits to the right of the decimal point. For example, the number 123456.789 has 9 total digits, so if you try to store it in a float variable, you may lose precision.

If you need to represent numbers with more than 7 decimal digits accurately, you can use the `double` data type, which has a precision of about 15-16 decimal digits.

The sign is not counted as a digit of precision in a float variable. The precision of a float variable refers to the number of significant digits it can represent without losing accuracy. The sign of a number (positive or negative) is stored separately and does not affect the precision of the number.

## Installation

### Arduino Library Manager
This library is not yet registered with the Arduino Library Manager. You can install it manually or by importing the .zip file.

Since version 1.1.0 the repository follows the Arduino library specification (`library.properties`, `keywords.txt` and `examples/` at the root, sources in `src/`), so the `.zip` install and the manual copy both work.

### Importing .zip
1.  Download the latest release as a .zip file from the GitHub repository.
2.  In the Arduino IDE, go to `Sketch` > `Include Library` > `Add .ZIP Library...`.
3.  Select the downloaded .zip file.

### Manual Installation
1.  Clone this repository or download it as a .zip file and extract it.
2.  Move the extracted folder (should be named `DataConversion` or similar) to your Arduino libraries folder. This is typically found in:
    *   Windows: `Documents\Arduino\libraries\`
    *   macOS: `~/Documents/Arduino/libraries/`
    *   Linux: `~/Arduino/libraries/`
3.  Restart the Arduino IDE.

### PlatformIO
```ini
lib_deps = https://github.com/Merdock1/DataConversion.git#v1.7.2
```

### ESP-IDF
The library does not use any Arduino API, so it works as a plain ESP-IDF
component (see [`CMakeLists.txt`](CMakeLists.txt)):

```bash
cd <your-esp-idf-project>
git clone https://github.com/Merdock1/DataConversion.git components/DataConversion
```

## Usage

Here are some basic examples of how to use the library:

```cpp
#include <Arduino.h>
#include <DataConversion.h>

void setup() {
  Serial.begin(115200);

  // Example 1: Splitting a uint32_t into two uint16_t words
  uint32_t myUint32 = 0xABCDEF12;
  uint16_t words32[2];
  DataConversion::splitUint32ToUint16(myUint32, words32[0], words32[1]);
  Serial.print("Original uint32_t: 0x");
  Serial.println(myUint32, HEX);
  Serial.print("Word 0 (MSW): 0x");
  Serial.print(words32[0], HEX);
  Serial.print(", Word 1 (LSW): 0x");
  Serial.println(words32[1], HEX); // Expected: words32[0]=0xABCD, words32[1]=0xEF12

  // Example 2: Merging two uint16_t words into a float
  uint16_t floatWords[2];
  floatWords[0] = 0x41F0; // MSW for 30.0f (approx)
  floatWords[1] = 0x0000; // LSW
  float myFloat = DataConversion::mergeUint16ToFloat32(floatWords[0], floatWords[1]);
  Serial.print("\nMerged float: ");
  Serial.println(myFloat);

  // Example 3: Using bit manipulation - set a bit
  uint16_t myRegister = 0b1010101010101010; // 43690
  Serial.print("\nOriginal register: 0b");
  Serial.println(myRegister, BIN);
  
  // 0xAAAA = 0b1010101010101010: bit 3 is already 1, so setBit(...,3)
  // would do nothing. Bit 2 is used instead, which is 0.
  myRegister = DataConversion::setBit(myRegister, 2); // Set bit 2 (0-indexed)
  Serial.print("After setting bit 2: 0b");
  Serial.println(myRegister, BIN); // Expected: 0b1010101010101110 = 0xAAAE (43694)
  
  bool bit5status = DataConversion::readBit(myRegister, 5);
  Serial.print("Status of bit 5: ");
  Serial.println(bit5status ? "Set" : "Clear");

}

void loop() {
  // put your main code here, to run repeatedly:
}
```

## API Reference

The library provides a set of static methods within the `DataConversion` class.

### Conversion Functions:
These functions convert data to and from individual `uint16_t` words passed by reference, following the `ABCD` layout by default (Most Significant Word first, bytes untouched).

*   `static size_t splitStringToUint16(const char *text, uint16_t *words, uint16_t wordCount);`
*   `static size_t mergeUint16ToString(const uint16_t *words, uint16_t wordCount, char *dest, size_t destSize);`
*   `static uint16_t mergeBoolsToUint16(const bool *states, uint8_t count);`
*   `static void splitUint16ToBools(uint16_t valueUi16, bool *states, uint8_t count);`
*   `static uint16_t mergeBoolToUint16(bool value);`
*   `static bool splitUint16ToBool(uint16_t valueUi16);`
*   `static uint16_t mergeInt8ToUint16(int8_t firstI8Value, int8_t secondI8Value);`
*   `static void splitUint16ToInt8(uint16_t valueUi16, int8_t &firstI8Value, int8_t &secondI8Value);`
*   `static uint16_t mergeUint8ToUint16(uint8_t firstUi8Value, uint8_t secondUi8Value);`
*   `static void splitUint16ToUint8(uint16_t valueUi16, uint8_t &firstUi8Value, uint8_t &secondUi8Value);`
*   `static int32_t mergeUint16ToInt32(uint16_t ui16part1, uint16_t ui16part2);`
*   `static void splitInt32ToUint16(int32_t valueI32, uint16_t &ui16part1, uint16_t &ui16part2);`
*   `static uint32_t mergeUint16ToUint32(uint16_t ui16part1, uint16_t ui16part2);`
*   `static void splitUint32ToUint16(uint32_t valueUi32, uint16_t &ui16part1, uint16_t &ui16part2);`
*   `static float mergeUint16ToFloat32(uint16_t ui16part1, uint16_t ui16part2);`
*   `static void splitFloat32ToUint16(float valueF32, uint16_t &ui16part1, uint16_t &ui16part2);`
*   `static int64_t mergeUint16ToInt64(uint16_t p1, uint16_t p2, uint16_t p3, uint16_t p4);`
*   `static void splitInt64ToUint16(int64_t val, uint16_t &p1, uint16_t &p2, uint16_t &p3, uint16_t &p4);`
*   `static uint64_t mergeUint16ToUint64(uint16_t p1, uint16_t p2, uint16_t p3, uint16_t p4);`
*   `static void splitUint64ToUint16(uint64_t val, uint16_t &p1, uint16_t &p2, uint16_t &p3, uint16_t &p4);`
*   `static double mergeUint16ToDouble(uint16_t p1, uint16_t p2, uint16_t p3, uint16_t p4);`
*   `static void splitDoubleToUint16(double val, uint16_t &p1, uint16_t &p2, uint16_t &p3, uint16_t &p4);`
*   `static uint8_t doubleBytes();` — returns `4` on AVR, `8` on ESP8266/ESP32/PC.

### Bit Manipulation Functions (for `uint16_t`):
*   `static uint16_t setBit(uint16_t data, uint8_t bitPosition);`
*   `static uint16_t clearBit(uint16_t data, uint8_t bitPosition);`
*   `static bool readBit(uint16_t data, uint8_t bitPosition);`
*   `static uint16_t toggleBit(uint16_t data, uint8_t bitPosition);`

Every 32-bit and 64-bit conversion has three shapes: the reference version, a version with a trailing `DataConversion::Order`, and an **array version** that takes or fills `uint16_t words[]`, which is what Modbus stacks hand over:

```cpp
uint16_t words[2];
DataConversion::splitUint32ToUint16(0x12345678u, words, DataConversion::Order::CDAB);
uint32_t value = DataConversion::mergeUint16ToUint32(words, DataConversion::Order::CDAB);
```

The order argument (`ABCD`, `CDAB`, `BADC`, `DCBA`) defaults to `ABCD`. The version without it uses `Order::ABCD`, so existing code keeps working unchanged:

```cpp
uint16_t w1, w2;
DataConversion::splitUint32ToUint16(0x12345678u, w1, w2, DataConversion::Order::CDAB);
// w1 = 0x5678, w2 = 0x1234
```

Detailed API documentation is available in the Doxygen comments within `DataConversion.h`.

## Examples

The library includes several examples in the `examples/` directory (one folder per sketch, as required by the Arduino IDE) to demonstrate its usage:

*   **`ExampleAll.ino`**: A comprehensive demonstration showing how to use all merge and split functions for various data types. It also includes usage of the bit manipulation functions.
*   **`NewBitManipulation.ino`**: Specifically highlights the usage of the new bit manipulation functions (`setBit`, `clearBit`, `readBit`, `toggleBit`).
*   **`BitStatesInRegister.ino`**: 16 discrete states (alarms, valves, limits) kept in one holding register, packed and unpacked with `mergeBoolsToUint16()`/`splitUint16ToBools()` and edited bit by bit. Runs on any board, including an Arduino Uno.
*   **`ReadModifyWrite.ino`**: Modbus TCP master that reads a holding register from a remote device, changes one of its 16 states and writes the whole word back (FC 03 + FC 06). Needs ESP8266/ESP32 and a slave on the network.
*   **`ArrayOverloads.ino`**: the three shapes of the same conversion (by reference, with an `Order`, and with a `uint16_t words[]` array), and a 64-bit round trip through four registers. Runs on any board, including an Arduino Uno.
*   **`BitTo16bitRegister.ino`**: Shows how to read and write individual bits of a 16-bit register using the library's bit manipulation functions. This example demonstrates their use as a platform-independent alternative to Arduino's built-in `bitRead()` and `bitWrite()`.
*   Other examples (e.g., `SplitMergeInt8ToUInt16.ino`, `SplitMergeUint16ToFloat32.ino`, etc.) provide focused demonstrations for specific data type conversions.

**Board requirements:** `NewBitManipulation`, `BitStatesInRegister` and `ArrayOverloads` run on any board, including an Arduino Uno (they use nothing but `Serial`). The other eleven examples use `ModbusIP_ESP8266.h` from the [modbus-esp8266](https://github.com/emelianov/modbus-esp8266) library and WiFi, so they need an **ESP8266 or ESP32**; they do not run on AVR boards. All of them print to the Serial Monitor at 115200 baud.

## Audit Against the Modbus Specification

Everything below was checked against the *MODBUS Application Protocol Specification V1.1b3* published by the Modbus Organization. The document itself is downloadable from [modbus.org/specifications](https://www.modbus.org/specifications) after accepting its licence.

### What the specification fixes

| Topic | What the spec says | What this library does |
| --- | --- | --- |
| Byte order | §4.2 *Data Encoding*: "MODBUS uses a ‘big-Endian’ representation for address and data items… the most significant byte is sent first" | Never reorders the bytes inside a register. The `uint16_t` value goes out MSB first, which is the job of the Modbus stack |
| Register size | A holding register is 16 bits, `0x0000`–`0xFFFF`, addressed from 0 | Every value is expressed as a sequence of `uint16_t` words |
| Coils (1 bit) | FC 01/05/15: coils are **packed one per bit, 8 per byte**, and the LSB of the first byte is the first coil | `mergeBoolToUint16`/`splitUint16ToBool` are **not** for coils: they encode a 0/1 value inside a holding register. For coils, use the coil functions of your Modbus stack |
| Request limits | FC 03 reads at most 125 registers; FC 16 writes at most 123 registers | A 64-bit value uses 4 registers, so the number of values per request is bounded by these limits |

### What the specification does NOT define

*   **Multi-register types.** Modbus has no 32-bit or 64-bit type: a register is always 16 bits. The order of the registers that hold a 32/64-bit value is a manufacturer convention. That is exactly why `Order` (`ABCD`/`CDAB`/`BADC`/`DCBA`) exists and why it must match the peer device.
*   **DATETIME and BCD** are vendor-specific. This library does not implement them; encode them following the device documentation.
*   **ASCII** is not a register type either. Two characters per register with the first character in the high byte is the widespread convention, and that is what `splitStringToUint16`/`mergeUint16ToString` implement.

### Integration test: a Python slave and a C++ master

The unit tests check the conversions, but not the bytes on the wire. `scripts/sim/` closes that gap with a real Modbus TCP conversation:

* `modbus_slave.py` — a minimal Modbus TCP slave (FC 03, 06 and 16) with no dependencies beyond the Python standard library.
* `rmw_master.cpp` — a C++ master built with `g++` that links this library and performs the whole sequence.
* `run_sim.sh` — starts the slave, compiles the master, runs the checks and shows every frame the slave received.

```bash
./scripts/sim/run_sim.sh
```

It checks that read–modify–write preserves the other 15 states, that `CDAB` really puts `0x5678 0x1234` on the wire for `0x12345678`, that a 64-bit value survives four registers, and that an ASCII string comes back identical. It runs on every push in the CI.

## Supported Platforms

| Platform | `double` | 64-bit integers | Verified |
| --- | --- | --- | --- |
| AVR (ATmega328P) | 4 bytes | yes | compiled with avr-g++ 7.3 |
| ESP8266 | 8 bytes | yes | compiled with xtensa-lx106 |
| ESP32 | 8 bytes | yes | compiled with xtensa-esp32 |
| STM32 (Cortex-M0/M4) | 8 bytes | yes | compiled with arm-none-eabi-g++ 7.2 |
| PC (x86-64) | 8 bytes | yes | 42 unit tests under UBSan + ASan |

The library uses fixed-width types (`uint8_t`, `int32_t`, ...) and never assumes that `int` is 16 or 32 bits, so it behaves the same on AVR, ESP and STM32.

## Building and Testing

The library has no `setup()`/`loop()` of its own, so the entry point is `pio test` (not `pio run`):

```bash
pio test -e native                    # 42 unit tests on the PC (41 on a board), with UBSan + ASan
pio test -e esp32                     # same tests on an ESP32 board
pio test -e uno                       # same tests on an Arduino Uno
pio test -e uno --without-uploading   # compile only, no board needed
pio test -e uno-sim --without-uploading  # run the suite on AVR with simavr (apt install simavr)
./scripts/build_examples.sh           # compile all 14 examples
./scripts/build_examples.sh ExampleAll  # compile a single example
```

The suite has 42 cases (41 on a board, since the long-string one needs PC memory) and covers round trips for every type, the four register orders for every type, Rapid Scada compatibility, ASCII strings including one longer than 65535 characters, NaN and infinities, the packing of 16 one-bit states, the bit-manipulation edge cases (bit 15, out-of-range positions) and the AVR layout of `double`.

## Changelog

See [CHANGELOG.md](CHANGELOG.md) for the release history ([español](CHANGELOG.es.md)).

## Credits

*   **Fernando Montes de Oca** — author and maintainer.
*   **DeepSeek Harness** (DeepSeek V4.1 Flash, reasoning effort: High) — AI collaborator: code review, the memory and undefined-behaviour fixes released in 1.1.0, the configurable register order, the Unity test suite and the documentation released in 1.2.0.

## Versioning

The library follows [SemVer](https://semver.org/):

* **patch** — fixes that do not change the public API;
* **minor** — new functions, new enums, or a change in a return type (widening
  `uint16_t` to `size_t` is source compatible, but it is still an API change);
* **major** — removed or renamed functions.

Known exception: `v1.5.2` widened the return type of `splitStringToUint16()`
from `uint16_t` to `size_t` inside a patch release. It was documented as a fix
because it corrected a wrap-around bug; from now on, a change like that goes in
a minor release.

## Contributing

Contributions are welcome! If you find any issues or have suggestions for improvements, please open an issue or submit a pull request on the GitHub repository.

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
