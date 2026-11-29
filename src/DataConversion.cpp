#include "DataConversion.h"

#include <float.h>
#include <string.h>

// The IEEE 754 format of `float` (4 bytes) and `double` (8 bytes) is the same
// on AVR, ESP8266, ESP32, STM32 and a PC. The only difference is that on AVR
// `double` is 4 bytes, that is, identical to `float`.
static_assert(sizeof(float) == 4,
              "DataConversion requires a 4 byte float (IEEE 754 binary32)");
static_assert(FLT_RADIX == 2 && FLT_MANT_DIG == 24 && FLT_MAX_EXP == 128,
              "DataConversion requires IEEE 754 binary32 for float");
static_assert(sizeof(double) == 4 || sizeof(double) == 8,
              "DataConversion only supports a 4 byte (AVR) or an 8 byte double");
#if defined(__SIZEOF_DOUBLE__) && (__SIZEOF_DOUBLE__ == 8)
static_assert(DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024,
              "DataConversion requires IEEE 754 binary64 for an 8 byte double");
#elif defined(__SIZEOF_DOUBLE__)
static_assert(DBL_MANT_DIG == 24 && DBL_MAX_EXP == 128,
              "DataConversion requires a 4 byte double to be IEEE 754 binary32");
#else
static_assert((sizeof(double) == 8 && DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024) ||
                  (sizeof(double) == 4 && DBL_MANT_DIG == 24 && DBL_MAX_EXP == 128),
              "DataConversion requires an IEEE 754 binary64 or binary32 double");
#endif

namespace {

// Bit pattern reinterpretation without undefined behaviour.
// The standard does not guarantee pointer access between incompatible types
// (strict aliasing) nor conversions between signed and unsigned types, so the
// memory is copied, which preserves the exact bit pattern.
inline int8_t asInt8(uint8_t value)
{
    int8_t result;
    memcpy(&result, &value, sizeof(result));
    return result;
}

inline int32_t asInt32(uint32_t value)
{
    int32_t result;
    memcpy(&result, &value, sizeof(result));
    return result;
}

inline int64_t asInt64(uint64_t value)
{
    int64_t result;
    memcpy(&result, &value, sizeof(result));
    return result;
}

// Packs the bit pattern of a `double` into a 64 bit integer.
// The size is resolved at compile time: no dead branch is left.
// On AVR (4 byte `double`, the same as `float`) the useful value lives in the
// low 32 bits and the high ones stay at zero, whatever the endianness.
#if defined(__SIZEOF_DOUBLE__) && (__SIZEOF_DOUBLE__ == 8)
// 64 bit double (ESP8266, ESP32, STM32, PC): the full IEEE 754 pattern.
inline uint64_t doubleToBits(double value)
{
    uint64_t bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

inline double bitsToDouble(uint64_t bits)
{
    double value = 0.0;
    memcpy(&value, &bits, sizeof(value));
    return value;
}
#elif defined(__SIZEOF_DOUBLE__)
// 4 byte double (AVR): the useful value lives in the low 32 bits.
static_assert(sizeof(double) == 4, "a 4 byte double is expected on this platform");

inline uint64_t doubleToBits(double value)
{
    uint32_t low = 0;
    memcpy(&low, &value, sizeof(low));
    return (uint64_t)low;
}

inline double bitsToDouble(uint64_t bits)
{
    const uint32_t low = (uint32_t)bits;
    double value = 0.0;
    memcpy(&value, &low, sizeof(low));
    return value;
}
#else
// Compiler that does not define __SIZEOF_DOUBLE__ (MSVC, for example): it is
// decided with sizeof(double), which is still a compile time constant. Both
// branches copy correct sizes, so neither of them can overflow.
inline uint64_t doubleToBits(double value)
{
    uint64_t bits = 0;
    if (sizeof(double) >= sizeof(uint64_t)) {
        memcpy(&bits, &value, sizeof(bits));
    } else {
        uint32_t low = 0;
        memcpy(&low, &value, sizeof(low));
        bits = (uint64_t)low;
    }
    return bits;
}

inline double bitsToDouble(uint64_t bits)
{
    double value = 0.0;
    if (sizeof(value) >= sizeof(uint64_t)) {
        memcpy(&value, &bits, sizeof(value));
    } else {
        const uint32_t low = (uint32_t)bits;
        memcpy(&value, &low, sizeof(low));
    }
    return value;
}
#endif

// Reverses the registers and/or the bytes of a 2 or 4 register value.
// The operation is its own inverse: it works for splitting and for merging.
inline void applyOrder(uint16_t *words, uint8_t count, DataConversion::Order order)
{
    const bool reverseWords = (order == DataConversion::Order::CDAB ||
                               order == DataConversion::Order::DCBA);
    const bool swapBytes = (order == DataConversion::Order::BADC ||
                            order == DataConversion::Order::DCBA);

    if (reverseWords) {
        for (uint8_t i = 0; i < (uint8_t)(count / 2); ++i) {
            const uint16_t tmp = words[i];
            words[i] = words[count - 1u - i];
            words[count - 1u - i] = tmp;
        }
    }
    if (swapBytes) {
        for (uint8_t i = 0; i < count; ++i) {
            const uint16_t w = words[i];
            words[i] = (uint16_t)((w >> 8) | (uint16_t)(w << 8));
        }
    }
}

} // namespace

// Combines two values of type int8_t into one uint16_t word
uint16_t DataConversion::mergeInt8ToUint16(int8_t firstI8Value, int8_t secondI8Value)
{
    return (uint16_t)(((uint16_t)(uint8_t)firstI8Value << 8) |
                      (uint16_t)(uint8_t)secondI8Value);
}

// Separates a word of type uint16_t into two values of type int8_t
void DataConversion::splitUint16ToInt8(uint16_t valueUi16, int8_t &firstI8Value, int8_t &secondI8Value)
{
    firstI8Value = asInt8((uint8_t)(valueUi16 >> 8));
    secondI8Value = asInt8((uint8_t)(valueUi16 & 0xFFu));
}

// Packs a boolean (1 bit) value into a word
uint16_t DataConversion::mergeBoolToUint16(bool value)
{
    return value ? (uint16_t)1u : (uint16_t)0u;
}

// Extracts a boolean (1 bit) value from a word
bool DataConversion::splitUint16ToBool(uint16_t valueUi16)
{
    return valueUi16 != 0;
}

// Combines two values of type uint8_t into one uint16_t word
uint16_t DataConversion::mergeUint8ToUint16(uint8_t firstUi8Value, uint8_t secondUi8Value)
{
    return (uint16_t)(((uint16_t)firstUi8Value << 8) | (uint16_t)secondUi8Value);
}

// Separates a word of type uint16_t into two values of type uint8_t
void DataConversion::splitUint16ToUint8(uint16_t valueUi16, uint8_t &firstUi8Value, uint8_t &secondUi8Value)
{
    firstUi8Value = (uint8_t)(valueUi16 >> 8);
    secondUi8Value = (uint8_t)(valueUi16 & 0xFFu);
}

// Packs up to 16 one-bit states into a word (bit 0 = first state).
uint16_t DataConversion::mergeBoolsToUint16(const bool *states, uint8_t count)
{
    uint16_t word = 0;
    if (states == nullptr || count == 0) {
        return 0;
    }
    if (count > 16) {
        count = 16;
    }
    for (uint8_t i = 0; i < count; ++i) {
        if (states[i]) {
            word = (uint16_t)(word | ((uint16_t)1u << i));
        }
    }
    return word;
}

// Extracts up to 16 one-bit states from a word (bit 0 = first state).
void DataConversion::splitUint16ToBools(uint16_t valueUi16, bool *states, uint8_t count)
{
    if (states == nullptr || count == 0) {
        return;
    }
    if (count > 16) {
        count = 16;
    }
    for (uint8_t i = 0; i < count; ++i) {
        states[i] = (((uint16_t)(valueUi16 >> i)) & 0x1u) != 0;
    }
}

// Packs an ASCII string into registers: two characters per register, the first
// one in the most significant byte (Modbus convention).
size_t DataConversion::splitStringToUint16(const char *text, uint16_t *words, uint16_t wordCount)
{
    size_t written = 0;
    if (words == nullptr || wordCount == 0) {
        return 0;
    }

    for (uint16_t i = 0; i < wordCount; ++i) {
        uint8_t high = 0;
        uint8_t low = 0;

        if (text != nullptr && text[written] != '\0') {
            high = (uint8_t)text[written];
            ++written;
        }
        if (text != nullptr && text[written] != '\0') {
            low = (uint8_t)text[written];
            ++written;
        }
        words[i] = (uint16_t)(((uint16_t)high << 8) | (uint16_t)low);
    }
    return written;
}

// Rebuilds an ASCII string from registers. Stops at the first zero byte.
size_t DataConversion::mergeUint16ToString(const uint16_t *words, uint16_t wordCount, char *dest, size_t destSize)
{
    size_t written = 0;
    if (dest == nullptr || destSize == 0) {
        return 0;
    }

    if (words != nullptr) {
        for (uint16_t i = 0; i < wordCount && (written + 1) < destSize; ++i) {
            const char high = (char)(uint8_t)(words[i] >> 8);
            if (high == '\0') {
                break;
            }
            dest[written] = high;
            ++written;

            if ((written + 1) >= destSize) {
                break;
            }
            const char low = (char)(uint8_t)(words[i] & 0xFFu);
            if (low == '\0') {
                break;
            }
            dest[written] = low;
            ++written;
        }
    }

    dest[written] = '\0';
    return written;
}

// ---------------------------------------------------------------------------
// 32 bits (2 registers)
// ---------------------------------------------------------------------------

int32_t DataConversion::mergeUint16ToInt32(uint16_t ui16part1, uint16_t ui16part2)
{
    return mergeUint16ToInt32(ui16part1, ui16part2, Order::ABCD);
}

void DataConversion::splitInt32ToUint16(int32_t valueI32, uint16_t &ui16part1, uint16_t &ui16part2)
{
    splitInt32ToUint16(valueI32, ui16part1, ui16part2, Order::ABCD);
}

int32_t DataConversion::mergeUint16ToInt32(uint16_t ui16part1, uint16_t ui16part2, Order order)
{
    uint16_t words[2] = {ui16part1, ui16part2};
    applyOrder(words, 2, order);
    const uint32_t raw = ((uint32_t)words[0] << 16) | (uint32_t)words[1];
    return asInt32(raw);
}

void DataConversion::splitInt32ToUint16(int32_t valueI32, uint16_t &ui16part1, uint16_t &ui16part2, Order order)
{
    const uint32_t raw = (uint32_t)valueI32;
    uint16_t words[2];
    words[0] = (uint16_t)(raw >> 16);
    words[1] = (uint16_t)(raw & 0xFFFFu);
    applyOrder(words, 2, order);
    ui16part1 = words[0];
    ui16part2 = words[1];
}

uint32_t DataConversion::mergeUint16ToUint32(uint16_t ui16part1, uint16_t ui16part2)
{
    return mergeUint16ToUint32(ui16part1, ui16part2, Order::ABCD);
}

void DataConversion::splitUint32ToUint16(uint32_t valueUi32, uint16_t &ui16part1, uint16_t &ui16part2)
{
    splitUint32ToUint16(valueUi32, ui16part1, ui16part2, Order::ABCD);
}

uint32_t DataConversion::mergeUint16ToUint32(uint16_t ui16part1, uint16_t ui16part2, Order order)
{
    uint16_t words[2] = {ui16part1, ui16part2};
    applyOrder(words, 2, order);
    return ((uint32_t)words[0] << 16) | (uint32_t)words[1];
}

void DataConversion::splitUint32ToUint16(uint32_t valueUi32, uint16_t &ui16part1, uint16_t &ui16part2, Order order)
{
    uint16_t words[2];
    words[0] = (uint16_t)(valueUi32 >> 16);
    words[1] = (uint16_t)(valueUi32 & 0xFFFFu);
    applyOrder(words, 2, order);
    ui16part1 = words[0];
    ui16part2 = words[1];
}

float DataConversion::mergeUint16ToFloat32(uint16_t ui16part1, uint16_t ui16part2)
{
    return mergeUint16ToFloat32(ui16part1, ui16part2, Order::ABCD);
}

void DataConversion::splitFloat32ToUint16(float valueF32, uint16_t &ui16part1, uint16_t &ui16part2)
{
    splitFloat32ToUint16(valueF32, ui16part1, ui16part2, Order::ABCD);
}

float DataConversion::mergeUint16ToFloat32(uint16_t ui16part1, uint16_t ui16part2, Order order)
{
    uint16_t words[2] = {ui16part1, ui16part2};
    applyOrder(words, 2, order);
    const uint32_t raw = ((uint32_t)words[0] << 16) | (uint32_t)words[1];
    float value;
    memcpy(&value, &raw, sizeof(value));
    return value;
}

void DataConversion::splitFloat32ToUint16(float valueF32, uint16_t &ui16part1, uint16_t &ui16part2, Order order)
{
    uint32_t raw;
    memcpy(&raw, &valueF32, sizeof(raw));
    uint16_t words[2];
    words[0] = (uint16_t)(raw >> 16);
    words[1] = (uint16_t)(raw & 0xFFFFu);
    applyOrder(words, 2, order);
    ui16part1 = words[0];
    ui16part2 = words[1];
}

// ---------------------------------------------------------------------------
// 64 bits (4 registers)
// ---------------------------------------------------------------------------

int64_t DataConversion::mergeUint16ToInt64(uint16_t int64Part1, uint16_t int64Part2, uint16_t int64Part3, uint16_t int64Part4)
{
    return mergeUint16ToInt64(int64Part1, int64Part2, int64Part3, int64Part4, Order::ABCD);
}

void DataConversion::splitInt64ToUint16(int64_t valueI64, uint16_t &int64Part1, uint16_t &int64Part2, uint16_t &int64Part3, uint16_t &int64Part4)
{
    splitInt64ToUint16(valueI64, int64Part1, int64Part2, int64Part3, int64Part4, Order::ABCD);
}

int64_t DataConversion::mergeUint16ToInt64(uint16_t int64Part1, uint16_t int64Part2, uint16_t int64Part3, uint16_t int64Part4, Order order)
{
    uint16_t words[4] = {int64Part1, int64Part2, int64Part3, int64Part4};
    applyOrder(words, 4, order);
    uint64_t raw = 0;
    raw |= ((uint64_t)words[0] << 48);
    raw |= ((uint64_t)words[1] << 32);
    raw |= ((uint64_t)words[2] << 16);
    raw |= (uint64_t)words[3];
    return asInt64(raw);
}

void DataConversion::splitInt64ToUint16(int64_t valueI64, uint16_t &int64Part1, uint16_t &int64Part2, uint16_t &int64Part3, uint16_t &int64Part4, Order order)
{
    const uint64_t raw = (uint64_t)valueI64;
    uint16_t words[4];
    words[0] = (uint16_t)(raw >> 48);
    words[1] = (uint16_t)(raw >> 32);
    words[2] = (uint16_t)(raw >> 16);
    words[3] = (uint16_t)(raw & 0xFFFFu);
    applyOrder(words, 4, order);
    int64Part1 = words[0];
    int64Part2 = words[1];
    int64Part3 = words[2];
    int64Part4 = words[3];
}

uint64_t DataConversion::mergeUint16ToUint64(uint16_t uint64Part1, uint16_t uint64Part2, uint16_t uint64Part3, uint16_t uint64Part4)
{
    return mergeUint16ToUint64(uint64Part1, uint64Part2, uint64Part3, uint64Part4, Order::ABCD);
}

void DataConversion::splitUint64ToUint16(uint64_t valueUi64, uint16_t &uint64Part1, uint16_t &uint64Part2, uint16_t &uint64Part3, uint16_t &uint64Part4)
{
    splitUint64ToUint16(valueUi64, uint64Part1, uint64Part2, uint64Part3, uint64Part4, Order::ABCD);
}

uint64_t DataConversion::mergeUint16ToUint64(uint16_t uint64Part1, uint16_t uint64Part2, uint16_t uint64Part3, uint16_t uint64Part4, Order order)
{
    uint16_t words[4] = {uint64Part1, uint64Part2, uint64Part3, uint64Part4};
    applyOrder(words, 4, order);
    uint64_t raw = 0;
    raw |= ((uint64_t)words[0] << 48);
    raw |= ((uint64_t)words[1] << 32);
    raw |= ((uint64_t)words[2] << 16);
    raw |= (uint64_t)words[3];
    return raw;
}

void DataConversion::splitUint64ToUint16(uint64_t valueUi64, uint16_t &uint64Part1, uint16_t &uint64Part2, uint16_t &uint64Part3, uint16_t &uint64Part4, Order order)
{
    uint16_t words[4];
    words[0] = (uint16_t)(valueUi64 >> 48);
    words[1] = (uint16_t)(valueUi64 >> 32);
    words[2] = (uint16_t)(valueUi64 >> 16);
    words[3] = (uint16_t)(valueUi64 & 0xFFFFu);
    applyOrder(words, 4, order);
    uint64Part1 = words[0];
    uint64Part2 = words[1];
    uint64Part3 = words[2];
    uint64Part4 = words[3];
}

double DataConversion::mergeUint16ToDouble(uint16_t dblPart1, uint16_t dblPart2, uint16_t dblPart3, uint16_t dblPart4)
{
    return mergeUint16ToDouble(dblPart1, dblPart2, dblPart3, dblPart4, Order::ABCD);
}

void DataConversion::splitDoubleToUint16(double dblValue, uint16_t &dblPart1, uint16_t &dblPart2, uint16_t &dblPart3, uint16_t &dblPart4)
{
    splitDoubleToUint16(dblValue, dblPart1, dblPart2, dblPart3, dblPart4, Order::ABCD);
}

double DataConversion::mergeUint16ToDouble(uint16_t dblPart1, uint16_t dblPart2, uint16_t dblPart3, uint16_t dblPart4, Order order)
{
    uint16_t words[4] = {dblPart1, dblPart2, dblPart3, dblPart4};
    applyOrder(words, 4, order);
    uint64_t raw = 0;
    raw |= ((uint64_t)words[0] << 48);
    raw |= ((uint64_t)words[1] << 32);
    raw |= ((uint64_t)words[2] << 16);
    raw |= (uint64_t)words[3];
    return bitsToDouble(raw);
}

void DataConversion::splitDoubleToUint16(double dblValue, uint16_t &dblPart1, uint16_t &dblPart2, uint16_t &dblPart3, uint16_t &dblPart4, Order order)
{
    const uint64_t raw = doubleToBits(dblValue);
    uint16_t words[4];
    words[0] = (uint16_t)(raw >> 48);
    words[1] = (uint16_t)(raw >> 32);
    words[2] = (uint16_t)(raw >> 16);
    words[3] = (uint16_t)(raw & 0xFFFFu);
    applyOrder(words, 4, order);
    dblPart1 = words[0];
    dblPart2 = words[1];
    dblPart3 = words[2];
    dblPart4 = words[3];
}

// ---------------------------------------------------------------------------
// Variants over an array of registers
// ---------------------------------------------------------------------------

int32_t DataConversion::mergeUint16ToInt32(const uint16_t *words, Order order)
{
    if (words == nullptr) return 0;
    return mergeUint16ToInt32(words[0], words[1], order);
}

void DataConversion::splitInt32ToUint16(int32_t valueI32, uint16_t *words, Order order)
{
    if (words == nullptr) return;
    splitInt32ToUint16(valueI32, words[0], words[1], order);
}

uint32_t DataConversion::mergeUint16ToUint32(const uint16_t *words, Order order)
{
    if (words == nullptr) return 0;
    return mergeUint16ToUint32(words[0], words[1], order);
}

void DataConversion::splitUint32ToUint16(uint32_t valueUi32, uint16_t *words, Order order)
{
    if (words == nullptr) return;
    splitUint32ToUint16(valueUi32, words[0], words[1], order);
}

float DataConversion::mergeUint16ToFloat32(const uint16_t *words, Order order)
{
    if (words == nullptr) return 0.0f;
    return mergeUint16ToFloat32(words[0], words[1], order);
}

void DataConversion::splitFloat32ToUint16(float valueF32, uint16_t *words, Order order)
{
    if (words == nullptr) return;
    splitFloat32ToUint16(valueF32, words[0], words[1], order);
}

int64_t DataConversion::mergeUint16ToInt64(const uint16_t *words, Order order)
{
    if (words == nullptr) return 0;
    return mergeUint16ToInt64(words[0], words[1], words[2], words[3], order);
}

void DataConversion::splitInt64ToUint16(int64_t valueI64, uint16_t *words, Order order)
{
    if (words == nullptr) return;
    splitInt64ToUint16(valueI64, words[0], words[1], words[2], words[3], order);
}

uint64_t DataConversion::mergeUint16ToUint64(const uint16_t *words, Order order)
{
    if (words == nullptr) return 0;
    return mergeUint16ToUint64(words[0], words[1], words[2], words[3], order);
}

void DataConversion::splitUint64ToUint16(uint64_t valueUi64, uint16_t *words, Order order)
{
    if (words == nullptr) return;
    splitUint64ToUint16(valueUi64, words[0], words[1], words[2], words[3], order);
}

double DataConversion::mergeUint16ToDouble(const uint16_t *words, Order order)
{
    if (words == nullptr) return 0.0;
    return mergeUint16ToDouble(words[0], words[1], words[2], words[3], order);
}

void DataConversion::splitDoubleToUint16(double value, uint16_t *words, Order order)
{
    if (words == nullptr) return;
    splitDoubleToUint16(value, words[0], words[1], words[2], words[3], order);
}

// Size in bytes of a double on this platform.
uint8_t DataConversion::doubleBytes()
{
    return (uint8_t)sizeof(double);
}

// Sets a specific bit in a uint16_t value.
uint16_t DataConversion::setBit(uint16_t data, uint8_t bitPosition)
{
    if (bitPosition >= 16) return data;
    return (uint16_t)(data | ((uint16_t)1u << bitPosition));
}

// Clears a specific bit in a uint16_t value.
uint16_t DataConversion::clearBit(uint16_t data, uint8_t bitPosition)
{
    if (bitPosition >= 16) return data;
    return (uint16_t)(data & (uint16_t)~((uint16_t)1u << bitPosition));
}

// Reads a specific bit from a uint16_t value.
bool DataConversion::readBit(uint16_t data, uint8_t bitPosition)
{
    if (bitPosition >= 16) return false;
    return (((uint16_t)(data >> bitPosition)) & 0x1u) != 0;
}

// Toggles a specific bit in a uint16_t value.
uint16_t DataConversion::toggleBit(uint16_t data, uint8_t bitPosition)
{
    if (bitPosition >= 16) return data;
    return (uint16_t)(data ^ ((uint16_t)1u << bitPosition));
}
