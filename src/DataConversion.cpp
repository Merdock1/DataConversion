#include "DataConversion.h"

#include <string.h>

// El formato IEEE 754 de `float` (4 bytes) y `double` (8 bytes) es el mismo en
// AVR, ESP8266, ESP32 y en un PC. La unica diferencia es que en AVR `double`
// ocupa 4 bytes, es decir, es identico a `float`.
static_assert(sizeof(float) == 4,
              "DataConversion requiere float de 4 bytes (IEEE 754 binary32)");
static_assert(sizeof(double) == 4 || sizeof(double) == 8,
              "DataConversion solo soporta double de 4 bytes (AVR) u 8 bytes (IEEE 754 binary64)");

namespace {

// Reinterpretacion de patrones de bits sin comportamiento indefinido.
// El estandar no garantiza el acceso por puntero entre tipos incompatibles
// (strict aliasing) ni las conversiones entre tipos con signo y sin signo,
// asi que se copia la memoria, que preserva el patron exacto de bits.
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

// Empaca el patron de bits de un `double` en un entero de 64 bits.
// El tamano se resuelve en tiempo de compilacion: no queda rama muerta.
// En AVR (`double` de 4 bytes, igual a `float`) el valor util vive en los 32
// bits bajos y los altos quedan en cero, sin depender del endianness.
#if defined(__SIZEOF_DOUBLE__) && (__SIZEOF_DOUBLE__ == 8)
// double de 64 bits (ESP8266, ESP32, STM32, PC): patron IEEE 754 completo.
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
// double de 4 bytes (AVR): el valor util vive en los 32 bits bajos.
static_assert(sizeof(double) == 4, "double de 4 bytes esperado en esta plataforma");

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
// Compilador que no define __SIZEOF_DOUBLE__ (por ejemplo MSVC): se decide
// con sizeof(double), que igual es constante de compilacion. Las dos ramas
// copian tamanos correctos, asi que ninguna puede desbordar.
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

// Invierte los registros y/o los bytes de un valor de 2 o 4 registros.
// La operacion es su propia inversa: sirve tanto para separar como para unir.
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

// Empaqueta un valor booleano (1 bit) en una palabra
uint16_t DataConversion::mergeBoolToUint16(bool value)
{
    return value ? (uint16_t)1u : (uint16_t)0u;
}

// Extrae un valor booleano (1 bit) de una palabra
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

// Empaqueta hasta 16 estados de 1 bit en una palabra (bit 0 = primer estado).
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

// Extrae hasta 16 estados de 1 bit desde una palabra (bit 0 = primer estado).
void DataConversion::splitUint16ToBools(uint16_t valueUi16, bool *states, uint8_t count)
{
    if (states == nullptr || count == 0) {
        return;
    }
    if (count > 16) {
        count = 16;
    }
    for (uint8_t i = 0; i < count; ++i) {
        states[i] = ((valueUi16 >> i) & 0x1u) != 0;
    }
}

// Empaqueta una cadena ASCII en registros: dos caracteres por registro,
// el primero en el byte mas significativo (convencion Modbus).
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

// Reconstruye una cadena ASCII desde registros. Corta en el primer byte nulo.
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
// 32 bits (2 registros)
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
// 64 bits (4 registros)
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
// Variantes sobre un array de registros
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

// Cantidad de bytes que ocupa un double en esta plataforma.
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
    return ((data >> bitPosition) & 0x1u) != 0;
}

// Toggles a specific bit in a uint16_t value.
uint16_t DataConversion::toggleBit(uint16_t data, uint8_t bitPosition)
{
    if (bitPosition >= 16) return data;
    return (uint16_t)(data ^ ((uint16_t)1u << bitPosition));
}
