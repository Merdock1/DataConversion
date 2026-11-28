#ifndef DataConversion_h
#define DataConversion_h

#include <stddef.h>
#include <stdint.h>

/*
 * DataConversion: union y separacion de registros Modbus.
 *
 * Las conversiones trabajan con el patron de bits de cada tipo, por lo que el
 * resultado es el mismo en AVR, ESP8266, ESP32 y en un PC. No dependen de
 * Arduino.h: la libreria se puede compilar tambien como C++ estandar.
 *
 * ATENCION (double): en AVR (Arduino Uno, Nano, Mega) `double` ocupa 4 bytes,
 * es decir, es identico a `float`. En esas placas las funciones de `double`
 * trabajan con 32 bits y dejan en cero las dos palabras mas significativas.
 * Usar doubleBytes() para conocer el tamano en tiempo de ejecucion.
 */

class DataConversion
{
public:
    // Es una clase de funciones estaticas: no se instancia.
    DataConversion() = delete;

    /**
     * Orden en que se envian los registros de un valor de 32 o 64 bits.
     *
     * El protocolo Modbus define el registro de 16 bits como big-endian: el
     * byte mas significativo viaja primero. Eso NO lo cambia esta libreria.
     * Lo que si es convencion del fabricante es el orden de los registros.
     *
     *   ABCD  MSW primero, bytes intactos (defecto, convencion habitual)
     *   CDAB  registros invertidos (LSW primero), bytes intactos
     *   BADC  bytes invertidos dentro de cada registro, MSW primero
     *   DCBA  todo invertido (equivale a little-endian completo)
     *
     * Equivalencia con el campo "byteOrder" del driver Modbus de RapidScada:
     *
     *   layout   2 bytes   4 bytes   8 bytes
     *   ABCD       10       3210      76543210
     *   CDAB       10       1032      10325476
     *   BADC       01       2301      67452301
     *   DCBA       01       0123      01234567
     */
    enum class Order : uint8_t
    {
        ABCD = 0, ///< MSW primero, bytes intactos (defecto)
        CDAB = 1, ///< registros invertidos
        BADC = 2, ///< bytes invertidos dentro de cada registro
        DCBA = 3  ///< registros y bytes invertidos
    };

    /**
     * Combines two values of type int8_t into one uint16_t word.
     *
     * @param firstI8Value The most significant byte.
     * @param secondI8Value The least significant byte.
     * @return The result of combining the bytes into a uint16_t word.
     */
    static uint16_t mergeInt8ToUint16(int8_t firstI8Value, int8_t secondI8Value);

    /**
     * Separates a word of type uint16_t into two values of type int8_t.
     *
     * @param valueUi16 the word uint16_t to separate.
     * @param firstI8Value Reference to the resulting most significant byte.
     * @param secondI8Value Reference to the resulting least significant byte.
     */
    static void splitUint16ToInt8(uint16_t valueUi16, int8_t &firstI8Value, int8_t &secondI8Value);

    /**
     * Empaqueta un valor booleano (1 bit) en una palabra.
     *
     * @param value El valor logico.
     * @return 1 si es verdadero, 0 si es falso.
     */
    static uint16_t mergeBoolToUint16(bool value);

    /**
     * Extrae un valor booleano (1 bit) de una palabra.
     *
     * @param valueUi16 La palabra de la que leer.
     * @return true si la palabra es distinta de 0.
     */
    static bool splitUint16ToBool(uint16_t valueUi16);

    /**
     * Empaqueta hasta 16 estados de 1 bit en una palabra.
     *
     * El primer elemento se guarda en el bit 0 (LSB) y el ultimo en el bit 15.
     * Es el patron que usan muchos equipos que guardan 16 alarmas o estados
     * dentro de un mismo registro de retencion.
     *
     * @param states Array de estados (true = 1, false = 0).
     * @param count Cantidad de estados a empaquetar (0 a 16).
     * @return La palabra con los estados empaquetados.
     */
    static uint16_t mergeBoolsToUint16(const bool *states, uint8_t count);

    /**
     * Extrae hasta 16 estados de 1 bit desde una palabra.
     *
     * El bit 0 va al primer elemento del array y el bit 15 al ultimo.
     *
     * @param valueUi16 La palabra de la que leer los estados.
     * @param states Array de destino.
     * @param count Cantidad de estados a extraer (0 a 16).
     */
    static void splitUint16ToBools(uint16_t valueUi16, bool *states, uint8_t count);

    /**
     * Empaqueta una cadena ASCII en registros de 16 bits.
     *
     * Convencion Modbus: dos caracteres por registro, el primero en el byte
     * mas significativo. Si la cadena es mas corta que wordCount*2 se rellena
     * con ceros; si es mas larga se trunca.
     *
     * @param text La cadena a empaquetar (puede ser nullptr).
     * @param words Array de destino, de wordCount registros.
     * @param wordCount Cantidad de registros a escribir.
     * @return La cantidad de caracteres empaquetados (sin contar el '\0').
     */
    static size_t splitStringToUint16(const char *text, uint16_t *words, uint16_t wordCount);

    /**
     * Reconstruye una cadena ASCII a partir de registros de 16 bits.
     *
     * Se detiene en el primer byte nulo (relleno) o al llenar el destino.
     * El resultado siempre queda terminado en '\0'.
     *
     * @param words Array de registros de origen (puede ser nullptr).
     * @param wordCount Cantidad de registros a leer.
     * @param dest Buffer de destino.
     * @param destSize Capacidad del buffer, incluido el terminador.
     * @return La cantidad de caracteres copiados, sin contar el '\0'.
     */
    static size_t mergeUint16ToString(const uint16_t *words, uint16_t wordCount, char *dest, size_t destSize);

    /**
     * Combines two values of type uint8_t into one uint16_t word.
     *
     * @param firstUi8Value The most significant byte.
     * @param secondUi8Value The least significant byte.
     * @return The result of combining the bytes into a uint16_t word.
     */
    static uint16_t mergeUint8ToUint16(uint8_t firstUi8Value, uint8_t secondUi8Value);

    /**
     * Separates a word of type uint16_t into two values of type uint8_t.
     *
     * @param valueUi16 The word uint16_t to separate.
     * @param firstUi8Value Reference to the resulting most significant byte.
     * @param secondUi8Value Reference to the resulting least significant byte.
     */
    static void splitUint16ToUint8(uint16_t valueUi16, uint8_t &firstUi8Value, uint8_t &secondUi8Value);

    /**
     * Combines two words of type uint16_t into one int32_t value.
     *
     * @param ui16part1 The most significant word.
     * @param ui16part2 The least significant word.
     * @return The result of combining the words into an int32_t value.
     */
    static int32_t mergeUint16ToInt32(uint16_t ui16part1, uint16_t ui16part2);

    /**
     * Separates a value of type int32_t into two words of type uint16_t.
     *
     * @param valueI32 The int32_t value to split.
     * @param ui16part1 Reference to the resulting most significant word.
     * @param ui16part2 Reference to the resulting least significant word.
     */
    static void splitInt32ToUint16(int32_t valueI32, uint16_t &ui16part1, uint16_t &ui16part2);

    /**
     * Combines two words of type uint16_t into one uint32_t value.
     *
     * @param ui16part1 The most significant word.
     * @param ui16part2 The least significant word.
     * @return The result of combining the words into a uint32_t value.
     */
    static uint32_t mergeUint16ToUint32(uint16_t ui16part1, uint16_t ui16part2);

    /**
     * Separates a value of type uint32_t into two words of type uint16_t.
     *
     * @param valueUi32 The uint32_t value to separate.
     * @param ui16part1 Reference to the resulting most significant word.
     * @param ui16part2 Reference to the resulting least significant word.
     */
    static void splitUint32ToUint16(uint32_t valueUi32, uint16_t &ui16part1, uint16_t &ui16part2);

    /**
     * Combines two uint16_t words into a float value.
     *
     * @param ui16part1 The most significant word.
     * @param ui16part2 The least significant word.
     * @return The result of combining the words into a float value.
     */
    static float mergeUint16ToFloat32(uint16_t ui16part1, uint16_t ui16part2);

    /**
     * Splits a float value into two uint16_t words.
     *
     * @param valueF32 The float value to split.
     * @param ui16part1 Reference to the resulting most significant word.
     * @param ui16part2 Reference to the resulting least significant word.
     */
    static void splitFloat32ToUint16(float valueF32, uint16_t &ui16part1, uint16_t &ui16part2);

    /**
     * Combines four uint16_t words into an int64_t value.
     *
     * @param int64Part1 The first word.
     * @param int64Part2 The second word.
     * @param int64Part3 The third word.
     * @param int64Part4 The fourth word.
     * @return The result of combining the words into an int64_t value.
     */
    static int64_t mergeUint16ToInt64(uint16_t int64Part1, uint16_t int64Part2, uint16_t int64Part3, uint16_t int64Part4);

    /**
     * Splits an int64_t value into four uint16_t words.
     *
     * @param valueI64 The int64_t value to split.
     * @param int64Part1 Reference to the resulting first word.
     * @param int64Part2 Reference to the resulting second word.
     * @param int64Part3 Reference to the resulting third word.
     * @param int64Part4 Reference to the resulting fourth word.
     */
    static void splitInt64ToUint16(int64_t valueI64, uint16_t &int64Part1, uint16_t &int64Part2, uint16_t &int64Part3, uint16_t &int64Part4);

    /**
     * Combines four uint16_t words into a uint64_t value.
     *
     * @param uint64Part1 The first word.
     * @param uint64Part2 The second word.
     * @param uint64Part3 The third word.
     * @param uint64Part4 The fourth word.
     * @return The result of combining the words into a uint64_t value.
     */
    static uint64_t mergeUint16ToUint64(uint16_t uint64Part1, uint16_t uint64Part2, uint16_t uint64Part3, uint16_t uint64Part4);

    /**
     * Splits a uint64_t value into four uint16_t words.
     *
     * @param valueUi64 The uint64_t value to split.
     * @param uint64Part1 Reference to the resulting first word.
     * @param uint64Part2 Reference to the resulting second word.
     * @param uint64Part3 Reference to the resulting third word.
     * @param uint64Part4 Reference to the resulting fourth word.
     */
    static void splitUint64ToUint16(uint64_t valueUi64, uint16_t &uint64Part1, uint16_t &uint64Part2, uint16_t &uint64Part3, uint16_t &uint64Part4);

    /**
     * Combines four uint16_t words into a double value.
     *
     * @param dblPart1 The first part of the double value.
     * @param dblPart2 The second part of the double value.
     * @param dblPart3 The third part of the double value.
     * @param dblPart4 The fourth part of the double value.
     * @return The result of combining the four parts into a double value.
     */
    static double mergeUint16ToDouble(uint16_t dblPart1, uint16_t dblPart2, uint16_t dblPart3, uint16_t dblPart4);

    /**
     * Splits a double value into four uint16_t parts.
     *
     * En AVR (double de 4 bytes) solo dos de las cuatro partes llevan
     * informacion y las otras dos valen 0. Cuales son depende del orden:
     *   - con Order::ABCD (defecto) o BADC -> partes 3 y 4;
     *   - con Order::CDAB o DCBA, que invierten los registros -> partes 1 y 2.
     * Ver doubleBytes().
     *
     * @param dblValue The double value to split.
     * @param dblPart1 Reference to the resulting first part.
     * @param dblPart2 Reference to the resulting second part.
     * @param dblPart3 Reference to the resulting third part.
     * @param dblPart4 Reference to the resulting fourth part.
     */
    static void splitDoubleToUint16(double dblValue, uint16_t &dblPart1, uint16_t &dblPart2, uint16_t &dblPart3, uint16_t &dblPart4);

    /**
     * Returns the size in bytes of `double` on the current platform.
     *
     * @return 4 en AVR (donde double es igual a float), 8 en ESP8266, ESP32 y PC.
     */
    static uint8_t doubleBytes();

    /**
     * @name Conversiones sobre un array de registros
     *
     * Las mismas conversiones, recibiendo o dejando los registros en un array
     * `uint16_t[]`. Es la forma natural de trabajar con las pilas Modbus, que
     * entregan y esperan los datos asi. El llamador garantiza que el array
     * tiene 2 elementos (32 bits) o 4 (64 bits).
     *
     * `order` es opcional y vale Order::ABCD por defecto.
     */
    ///@{
    static int32_t mergeUint16ToInt32(const uint16_t *words, Order order = Order::ABCD);
    static void splitInt32ToUint16(int32_t valueI32, uint16_t *words, Order order = Order::ABCD);
    static uint32_t mergeUint16ToUint32(const uint16_t *words, Order order = Order::ABCD);
    static void splitUint32ToUint16(uint32_t valueUi32, uint16_t *words, Order order = Order::ABCD);
    static float mergeUint16ToFloat32(const uint16_t *words, Order order = Order::ABCD);
    static void splitFloat32ToUint16(float valueF32, uint16_t *words, Order order = Order::ABCD);
    static int64_t mergeUint16ToInt64(const uint16_t *words, Order order = Order::ABCD);
    static void splitInt64ToUint16(int64_t valueI64, uint16_t *words, Order order = Order::ABCD);
    static uint64_t mergeUint16ToUint64(const uint16_t *words, Order order = Order::ABCD);
    static void splitUint64ToUint16(uint64_t valueUi64, uint16_t *words, Order order = Order::ABCD);
    static double mergeUint16ToDouble(const uint16_t *words, Order order = Order::ABCD);
    static void splitDoubleToUint16(double value, uint16_t *words, Order order = Order::ABCD);
    ///@}

    /**
     * @name Conversiones con orden de registros explicito
     *
     * Mismas conversiones que arriba, pero indicando en que orden viajan los
     * registros. Ver enum Order y la tabla de equivalencia con RapidScada.
     * Sirven para hablar con equipos que invierten las palabras o los bytes.
     */
    ///@{
    static int32_t mergeUint16ToInt32(uint16_t ui16part1, uint16_t ui16part2, Order order);
    static void splitInt32ToUint16(int32_t valueI32, uint16_t &ui16part1, uint16_t &ui16part2, Order order);
    static uint32_t mergeUint16ToUint32(uint16_t ui16part1, uint16_t ui16part2, Order order);
    static void splitUint32ToUint16(uint32_t valueUi32, uint16_t &ui16part1, uint16_t &ui16part2, Order order);
    static float mergeUint16ToFloat32(uint16_t ui16part1, uint16_t ui16part2, Order order);
    static void splitFloat32ToUint16(float valueF32, uint16_t &ui16part1, uint16_t &ui16part2, Order order);

    static int64_t mergeUint16ToInt64(uint16_t p1, uint16_t p2, uint16_t p3, uint16_t p4, Order order);
    static void splitInt64ToUint16(int64_t valueI64, uint16_t &p1, uint16_t &p2, uint16_t &p3, uint16_t &p4, Order order);
    static uint64_t mergeUint16ToUint64(uint16_t p1, uint16_t p2, uint16_t p3, uint16_t p4, Order order);
    static void splitUint64ToUint16(uint64_t valueUi64, uint16_t &p1, uint16_t &p2, uint16_t &p3, uint16_t &p4, Order order);
    static double mergeUint16ToDouble(uint16_t p1, uint16_t p2, uint16_t p3, uint16_t p4, Order order);
    static void splitDoubleToUint16(double value, uint16_t &p1, uint16_t &p2, uint16_t &p3, uint16_t &p4, Order order);
    ///@}

    /**
     * Sets a specific bit in a uint16_t value.
     *
     * @param data The original uint16_t value.
     * @param bitPosition The position of the bit to set (0-15).
     * @return The uint16_t value with the specified bit set.
     */
    static uint16_t setBit(uint16_t data, uint8_t bitPosition);

    /**
     * Clears a specific bit in a uint16_t value.
     *
     * @param data The original uint16_t value.
     * @param bitPosition The position of the bit to clear (0-15).
     * @return The uint16_t value with the specified bit cleared.
     */
    static uint16_t clearBit(uint16_t data, uint8_t bitPosition);

    /**
     * Reads a specific bit from a uint16_t value.
     *
     * @param data The uint16_t value to read from.
     * @param bitPosition The position of the bit to read (0-15).
     * @return True if the bit is set (1), false if it is clear (0).
     */
    static bool readBit(uint16_t data, uint8_t bitPosition);

    /**
     * Toggles a specific bit in a uint16_t value.
     *
     * @param data The original uint16_t value.
     * @param bitPosition The position of the bit to toggle (0-15).
     * @return The uint16_t value with the specified bit toggled.
     */
    static uint16_t toggleBit(uint16_t data, uint8_t bitPosition);
};

#endif
