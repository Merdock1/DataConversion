#include "DataConversion.h"

#include <string.h>

// El formato IEEE 754 de `float` (4 bytes) y `double` (8 bytes) es el mismo en
// AVR, ESP8266, ESP32 y en un PC. La unica diferencia es que en AVR `double`
// ocupa 4 bytes, es decir, es identico a `float`.
#if __cplusplus >= 201103L
static_assert(sizeof(float) == 4,
              "DataConversion requiere float de 4 bytes (IEEE 754 binary32)");
static_assert(sizeof(double) == 4 || sizeof(double) == 8,
              "DataConversion solo soporta double de 4 bytes (AVR) u 8 bytes (IEEE 754 binary64)");
#endif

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
// En plataformas de 64 bits el resultado es el patron IEEE 754 completo.
// En AVR (`double` de 4 bytes, igual a `float`) los 32 bits altos quedan en
// cero y el valor util vive en las dos palabras menos significativas.
// El patron se escribe siempre en los bits bajos, sin depender del endianness.
inline uint64_t doubleToBits(double value)
{
    if (sizeof(double) >= sizeof(uint64_t)) {
        uint64_t bits = 0;
        memcpy(&bits, &value, sizeof(bits));
        return bits;
    }
    uint32_t low = 0;
    memcpy(&low, &value, sizeof(double));
    return (uint64_t)low;
}

inline double bitsToDouble(uint64_t bits)
{
    if (sizeof(double) >= sizeof(uint64_t)) {
        double value = 0.0;
        memcpy(&value, &bits, sizeof(value));
        return value;
    }
    const uint32_t low = (uint32_t)bits;
    double value = 0.0;
    memcpy(&value, &low, sizeof(double));
    return value;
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

// Combines two words of type uint16_t into one int32_t value
int32_t DataConversion::mergeUint16ToInt32(uint16_t ui16part1, uint16_t ui16part2)
{
    // Se arma el patron de bits en un entero sin signo y se reinterpreta:
    // desplazar un valor con signo a la izquierda seria comportamiento
    // indefinido cuando el bit 31 cambia (p. ej. 0x8000 << 16).
    const uint32_t raw = ((uint32_t)ui16part1 << 16) | (uint32_t)ui16part2;
    return asInt32(raw);
}

// Separates a value of type int32_t into two words of type uint16_t
void DataConversion::splitInt32ToUint16(int32_t valueI32, uint16_t &ui16part1, uint16_t &ui16part2)
{
    // Se copia a un entero sin signo para que el desplazamiento sea logico
    // y no dependa de como el compilador trate el signo.
    const uint32_t raw = (uint32_t)valueI32;
    ui16part1 = (uint16_t)(raw >> 16);
    ui16part2 = (uint16_t)(raw & 0xFFFFu);
}

// Combines two words of type uint16_t into one uint32_t value
uint32_t DataConversion::mergeUint16ToUint32(uint16_t ui16part1, uint16_t ui16part2)
{
    return ((uint32_t)ui16part1 << 16) | (uint32_t)ui16part2;
}

// Separates a value of type uint32_t into two words of type uint16_t
void DataConversion::splitUint32ToUint16(uint32_t valueUi32, uint16_t &ui16part1, uint16_t &ui16part2)
{
    ui16part1 = (uint16_t)(valueUi32 >> 16);
    ui16part2 = (uint16_t)(valueUi32 & 0xFFFFu);
}

// Combines two uint16_t words into a float value.
float DataConversion::mergeUint16ToFloat32(uint16_t ui16part1, uint16_t ui16part2)
{
    const uint32_t raw = ((uint32_t)ui16part1 << 16) | (uint32_t)ui16part2;
    float value;
    memcpy(&value, &raw, sizeof(value));
    return value;
}

// Splits a float value into two uint16_t words.
void DataConversion::splitFloat32ToUint16(float valueF32, uint16_t &ui16part1, uint16_t &ui16part2)
{
    uint32_t raw;
    memcpy(&raw, &valueF32, sizeof(raw));
    ui16part1 = (uint16_t)(raw >> 16);
    ui16part2 = (uint16_t)(raw & 0xFFFFu);
}

// Combines four uint16_t words into an int64_t value.
int64_t DataConversion::mergeUint16ToInt64(uint16_t int64Part1, uint16_t int64Part2, uint16_t int64Part3, uint16_t int64Part4)
{
    uint64_t raw = 0;
    raw |= ((uint64_t)int64Part1 << 48);
    raw |= ((uint64_t)int64Part2 << 32);
    raw |= ((uint64_t)int64Part3 << 16);
    raw |= (uint64_t)int64Part4;
    return asInt64(raw);
}

// Splits an int64_t value into four uint16_t words.
void DataConversion::splitInt64ToUint16(int64_t valueI64, uint16_t &int64Part1, uint16_t &int64Part2, uint16_t &int64Part3, uint16_t &int64Part4)
{
    const uint64_t raw = (uint64_t)valueI64;
    int64Part1 = (uint16_t)(raw >> 48);
    int64Part2 = (uint16_t)(raw >> 32);
    int64Part3 = (uint16_t)(raw >> 16);
    int64Part4 = (uint16_t)(raw & 0xFFFFu);
}

// Combines four uint16_t words into a uint64_t value.
uint64_t DataConversion::mergeUint16ToUint64(uint16_t uint64Part1, uint16_t uint64Part2, uint16_t uint64Part3, uint16_t uint64Part4)
{
    uint64_t raw = 0;
    raw |= ((uint64_t)uint64Part1 << 48);
    raw |= ((uint64_t)uint64Part2 << 32);
    raw |= ((uint64_t)uint64Part3 << 16);
    raw |= (uint64_t)uint64Part4;
    return raw;
}

// Splits a uint64_t value into four uint16_t words.
void DataConversion::splitUint64ToUint16(uint64_t valueUi64, uint16_t &uint64Part1, uint16_t &uint64Part2, uint16_t &uint64Part3, uint16_t &uint64Part4)
{
    uint64Part1 = (uint16_t)(valueUi64 >> 48);
    uint64Part2 = (uint16_t)(valueUi64 >> 32);
    uint64Part3 = (uint16_t)(valueUi64 >> 16);
    uint64Part4 = (uint16_t)(valueUi64 & 0xFFFFu);
}

// Combines four uint16_t parts into a double value.
double DataConversion::mergeUint16ToDouble(uint16_t dblPart1, uint16_t dblPart2, uint16_t dblPart3, uint16_t dblPart4)
{
    uint64_t raw = 0;
    raw |= ((uint64_t)dblPart1 << 48);
    raw |= ((uint64_t)dblPart2 << 32);
    raw |= ((uint64_t)dblPart3 << 16);
    raw |= (uint64_t)dblPart4;
    return bitsToDouble(raw);
}

// Splits a double value into four uint16_t parts.
void DataConversion::splitDoubleToUint16(double dblValue, uint16_t &dblPart1, uint16_t &dblPart2, uint16_t &dblPart3, uint16_t &dblPart4)
{
    const uint64_t raw = doubleToBits(dblValue);
    dblPart1 = (uint16_t)(raw >> 48);
    dblPart2 = (uint16_t)(raw >> 32);
    dblPart3 = (uint16_t)(raw >> 16);
    dblPart4 = (uint16_t)(raw & 0xFFFFu);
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
