# Data types

Every value is expressed as a sequence of 16-bit words. The library covers the
sizes that a Modbus register table can hold, plus text.

| Size | Types | Words | Functions |
| --- | --- | --- | --- |
| 1 bit | `bool` | part of one register | `mergeBoolToUint16`, `splitUint16ToBool`, `mergeBoolsToUint16`, `splitUint16ToBools`, `setBit`, `clearBit`, `readBit`, `toggleBit` |
| 8 bit | `uint8_t`, `int8_t` | 1 (two bytes packed) | `mergeUint8ToUint16`, `splitUint16ToUint8`, `mergeInt8ToUint16`, `splitUint16ToInt8` |
| 16 bit | `uint16_t`, `int16_t` | 1 | native type, plus the bit helpers |
| 32 bit | `uint32_t`, `int32_t`, `float` | 2 | `split`/`merge`, with and without `Order` |
| 64 bit | `uint64_t`, `int64_t`, `double` | 4 (2 on AVR, where `double` = `float`) | `split`/`merge`, with and without `Order` |
| text | ASCII | ceil(chars / 2) | `splitStringToUint16`, `mergeUint16ToString` |

## Ranges

| Type | Minimum | Maximum |
| --- | --- | --- |
| `uint16_t` | 0 | 65535 |
| `int16_t` | -32768 | 32767 |
| `uint32_t` | 0 | 4 294 967 295 |
| `int32_t` | -2 147 483 648 | 2 147 483 647 |
| `int64_t` | -9 223 372 036 854 775 808 | 9 223 372 036 854 775 807 |
| `float` | -3.40e+38 | +3.40e+38 |
| `double` (8 bytes) | -1.79e+308 | +1.79e+308 |

The smallest positive normal values are `1.18e-38` (`float`) and `2.23e-308`
(`double`). `float` keeps 7 significant digits, `double` 15-16.

## Sizes per platform

| Type | AVR (bytes) | ESP8266/ESP32/STM32 (bytes) |
| --- | --- | --- |
| `int` | 2 | 4 |
| `long` | 4 | 4 |
| `long long` | 8 | 8 |
| `float` | 4 | 4 |
| `double` | **4** | 8 |
| `long double` | 4 | 8 |

The library uses fixed-width types on purpose: `int` is 16 bits on AVR and 32
on ESP, so relying on it would produce different register layouts on each
board.

## `double` on AVR

On AVR, `double` is 4 bytes: the same as `float`. It is a compiler property and
cannot be changed. Therefore:

* `splitDoubleToUint16()` leaves the value in two of the four parts: parts 3 and
  4 with `Order::ABCD` (default) or `BADC`, and parts 1 and 2 with `CDAB` or
  `DCBA`, which reverse the registers. The other two parts are `0`.
* `mergeUint16ToDouble()` reads the value from those same two parts and ignores
  the rest.
* A 64-bit double sent by a PLC is **not representable** on an AVR.
* Round trips (`split` then `merge`) are lossless on every platform.

`DataConversion::doubleBytes()` returns the real size at runtime.

## Strings

Two characters per register, the first one in the high byte:

```
"SPRY"  ->  0x5350  0x5259
```

`splitStringToUint16()` zero-pads the last register when the text has an odd
number of characters, and `mergeUint16ToString()` stops at the first zero byte,
which is the padding.
