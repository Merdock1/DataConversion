#ifndef DataConversion_h
#define DataConversion_h

#include <stddef.h>
#include <stdint.h>

/*
 * DataConversion: packing and unpacking of Modbus holding registers.
 *
 * The conversions work on the bit pattern of each type, so the result is the
 * same on AVR, ESP8266, ESP32, STM32 and a PC. They do not depend on
 * Arduino.h: the library also compiles as standard C++.
 *
 * WARNING (double): on AVR (Arduino Uno, Nano, Mega) `double` is 4 bytes, that
 * is, identical to `float`. On those boards the `double` functions work with
 * 32 bits and leave the two most significant words at zero. Use doubleBytes()
 * to find out the size at runtime.
 */

class DataConversion
{
public:
    // This class only holds static functions: it is not meant to be instantiated.
    DataConversion() = delete;

    /**
     * Order in which the registers of a 32 or 64 bit value are sent.
     *
     * The Modbus protocol defines the 16 bit register as big-endian: the most
     * significant byte travels first. This library does NOT change that. What
     * is a manufacturer convention is the order of the registers.
     *
     *   ABCD  MSW first, bytes untouched (default, usual convention)
     *   CDAB  words reversed (LSW first), bytes untouched
     *   BADC  bytes reversed inside each register, MSW first
     *   DCBA  everything reversed (full little-endian)
     *
     * Equivalence with the "byteOrder" field of the Rapid Scada Modbus driver:
     *
     *   layout   2 bytes   4 bytes   8 bytes
     *   ABCD       10       3210      76543210
     *   CDAB       10       1032      10325476
     *   BADC       01       2301      67452301
     *   DCBA       01       0123      01234567
     */
    enum class Order : uint8_t
    {
        ABCD = 0, ///< MSW first, bytes untouched (default)
        CDAB = 1, ///< words reversed
        BADC = 2, ///< bytes reversed inside each register
        DCBA = 3  ///< words and bytes reversed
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
     * Packs a boolean (1 bit) value into a word.
     *
     * @param value The logical value.
     * @return 1 if true, 0 if false.
     */
    static uint16_t mergeBoolToUint16(bool value);

    /**
     * Extracts a boolean (1 bit) value from a word.
     *
     * @param valueUi16 The word to read.
     * @return true if the word is not 0.
     */
    static bool splitUint16ToBool(uint16_t valueUi16);

    /**
     * Packs up to 16 one-bit states into a single word.
     *
     * The first element is stored in bit 0 (LSB) and the last one in bit 15.
     * This is the pattern used by many devices that keep 16 alarms or states
     * inside the same holding register.
     *
     * @param states Array of states (true = 1, false = 0).
     * @param count Number of states to pack. Values greater than 16 are
     *        treated as 16: elements from index 16 on are neither read nor
     *        written.
     * @return The word with the states packed.
     */
    static uint16_t mergeBoolsToUint16(const bool *states, uint8_t count);

    /**
     * Extracts up to 16 one-bit states from a word.
     *
     * Bit 0 goes to the first element of the array and bit 15 to the last one.
     *
     * @param valueUi16 The word to read the states from.
     * @param states Destination array.
     * @param count Number of states to extract. Values greater than 16 are
     *        treated as 16: elements from index 16 on are neither read nor
     *        written.
     */
    static void splitUint16ToBools(uint16_t valueUi16, bool *states, uint8_t count);

    /**
     * Packs an ASCII string into 16 bit registers.
     *
     * Modbus convention: two characters per register, the first one in the most
     * significant byte. If the string is shorter than wordCount*2 it is padded
     * with zeros; if it is longer it is truncated.
     *
     * @param text The string to pack (may be nullptr).
     * @param words Destination array of wordCount registers.
     * @param wordCount Number of registers to write.
     * @return The number of characters packed (not counting the '\0').
     *         An exact fit and a truncation return the same value; compare the
     *         result with strlen(text) to tell them apart.
     */
    static size_t splitStringToUint16(const char *text, uint16_t *words, uint16_t wordCount);

    /**
     * Rebuilds an ASCII string from 16 bit registers.
     *
     * It stops at the first zero byte (padding) or when the destination is
     * full. The result is always terminated with '\0'.
     *
     * @param words Source array of registers (may be nullptr).
     * @param wordCount Number of registers to read.
     * @param dest Destination buffer.
     * @param destSize Capacity of the buffer, terminator included.
     * @return The number of characters copied, not counting the '\0'. It does
     *         not report whether the destination was too small: compare it with
     *         the expected length to detect a truncated read.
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
     * On AVR (4 byte double) only two of the four parts carry information and
     * the other two are 0. Which ones depends on the order:
     *   - with Order::ABCD (default) or BADC -> parts 3 and 4;
     *   - with Order::CDAB or DCBA, which reverse the registers -> parts 1 and 2.
     * See doubleBytes().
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
     * @return 4 on AVR (where double is the same as float), 8 on ESP8266,
     *         ESP32, STM32 and a PC.
     */
    static uint8_t doubleBytes();

    /**
     * @name Conversions over an array of registers
     *
     * The same conversions, taking or leaving the registers in a
     * `uint16_t[]`. This is the natural way to work with Modbus stacks, which
     * hand over and expect the data like that. The caller guarantees that the
     * array has 2 elements (32 bits) or 4 (64 bits).
     *
     * `order` is optional and defaults to Order::ABCD.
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
     * @name Conversions with an explicit register order
     *
     * Same conversions as above, but stating the order in which the registers
     * travel. See the Order enum and the equivalence table with Rapid Scada.
     * They are for talking to devices that reverse the words or the bytes.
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
