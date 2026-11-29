#include <Arduino.h>
#include <DataConversion.h>

/*
  DataConversion Example - The three shapes of the same conversion

  Every 32 and 64 bit conversion has three forms:

    1. by reference:  splitUint32ToUint16(value, high, low)
    2. with an order: splitUint32ToUint16(value, high, low, Order::CDAB)
    3. with an array: splitUint32ToUint16(value, words, Order::CDAB)

  The third one is the natural shape when working with a Modbus stack, which
  hands the registers over as a uint16_t array. This sketch converts the same
  value with the three forms and checks that the array and the reference
  versions agree.

  It only uses Serial, so it runs on any board, Arduino Uno included.
*/

void printRegister(uint16_t value)
{
  Serial.print(F("0x"));
  if (value < 0x1000) Serial.print('0');
  if (value < 0x100) Serial.print('0');
  if (value < 0x10) Serial.print('0');
  Serial.print(value, HEX);
}

void setup()
{
  Serial.begin(115200);
  delay(200);

  const uint32_t value = 0x12345678u;

  Serial.println(F("DataConversion: the three shapes"));
  Serial.println(F("--------------------------------"));
  Serial.print(F("value: 0x"));
  Serial.println(value, HEX);
  Serial.println();

  // 1) by reference, default order (ABCD)
  uint16_t high = 0;
  uint16_t low = 0;
  DataConversion::splitUint32ToUint16(value, high, low);
  Serial.print(F("1) by reference, ABCD : "));
  printRegister(high);
  Serial.print(' ');
  printRegister(low);
  Serial.println();

  // 2) by reference, with an explicit order
  uint16_t orderedHigh = 0;
  uint16_t orderedLow = 0;
  DataConversion::splitUint32ToUint16(value, orderedHigh, orderedLow, DataConversion::Order::CDAB);
  Serial.print(F("2) by reference, CDAB : "));
  printRegister(orderedHigh);
  Serial.print(' ');
  printRegister(orderedLow);
  Serial.println();

  // 3) with an array, the shape a Modbus stack expects
  uint16_t words[2] = {0, 0};
  DataConversion::splitUint32ToUint16(value, words, DataConversion::Order::CDAB);
  Serial.print(F("3) array, CDAB        : "));
  printRegister(words[0]);
  Serial.print(' ');
  printRegister(words[1]);
  Serial.println();

  const bool agree = (words[0] == orderedHigh) && (words[1] == orderedLow);
  Serial.println(agree ? F("array and reference agree.")
                       : F("MISMATCH between shapes."));
  Serial.println();

  // Back to the value, from the array, with the same order
  const uint32_t restored = DataConversion::mergeUint16ToUint32(words, DataConversion::Order::CDAB);
  Serial.print(F("restored from the array: 0x"));
  Serial.println(restored, HEX);
  Serial.println(restored == value ? F("round trip OK.") : F("ROUND TRIP FAILED."));
  Serial.println();

  // 64 bits: four registers, same idea
  const uint16_t words64[4] = {0xDEAD, 0xBEEF, 0xCAFE, 0xBABE};
  Serial.print(F("64 bits from 4 registers: 0x"));
  const uint64_t value64 = DataConversion::mergeUint16ToUint64(words64);
  Serial.println((unsigned long)(value64 >> 32), HEX);
  Serial.println((unsigned long)value64, HEX);

  uint16_t back64[4];
  DataConversion::splitUint64ToUint16(value64, back64);
  const bool same64 = (back64[0] == words64[0]) && (back64[1] == words64[1]) &&
                      (back64[2] == words64[2]) && (back64[3] == words64[3]);
  Serial.println(same64 ? F("64 bit round trip OK.") : F("64 BIT ROUND TRIP FAILED."));

  Serial.println();
  Serial.println(F("Done."));
}

void loop()
{
  // Nothing to do here.
}
