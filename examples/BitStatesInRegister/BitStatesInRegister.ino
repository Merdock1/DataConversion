#include <Arduino.h>
#include <DataConversion.h>

/*
  DataConversion Example - 16 discrete states inside one holding register

  Many Modbus devices do not use coils for their binary signals: they keep 16
  states (alarms, valve positions, limits, running/paused flags) inside a
  single 16-bit holding register. Reading the register gives you all of them
  at once, which saves requests.

  This example shows both ways of working with that pattern:
    - setBit() / readBit() / clearBit() / toggleBit() to touch one state;
    - mergeBoolsToUint16() / splitUint16ToBools() to pack and unpack all 16.

  It only uses Serial, so it runs on Arduino Uno, ESP8266, ESP32 and STM32.
*/

enum StateIndex
{
  ST_PUMP_RUNNING,
  ST_VALVE_A_OPEN,
  ST_VALVE_B_OPEN,
  ST_TANK_FULL,
  ST_TANK_EMPTY,
  ST_HIGH_TEMP,
  ST_LOW_PRESSURE,
  ST_DOOR_OPEN,
  ST_EMERGENCY_STOP,
  ST_FILTER_CLOGGED,
  ST_LEVEL_ALARM,
  ST_FLOW_ALARM,
  ST_MOTOR_FAULT,
  ST_SENSOR_FAULT,
  ST_MAINTENANCE_MODE,
  ST_REMOTE_CONTROL,
  ST_COUNT
};

const char *stateName(uint8_t index)
{
  static const char *names[ST_COUNT] = {
      "PUMP_RUNNING",   "VALVE_A_OPEN",   "VALVE_B_OPEN",    "TANK_FULL",
      "TANK_EMPTY",     "HIGH_TEMP",      "LOW_PRESSURE",    "DOOR_OPEN",
      "EMERGENCY_STOP", "FILTER_CLOGGED", "LEVEL_ALARM",     "FLOW_ALARM",
      "MOTOR_FAULT",    "SENSOR_FAULT",   "MAINTENANCE",     "REMOTE_CONTROL"};
  return index < ST_COUNT ? names[index] : "?";
}

bool states[ST_COUNT];
uint16_t holdingRegister = 0; // the HR that the Modbus master reads

void printRegister(uint16_t value)
{
  Serial.print(F("HR = 0b"));
  for (int8_t bit = 15; bit >= 0; --bit)
  {
    Serial.print(DataConversion::readBit(value, bit) ? 1 : 0);
  }
  Serial.print(F("  = 0x"));
  Serial.println(value, HEX);
}

void setup()
{
  Serial.begin(115200);
  delay(200);

  Serial.println(F("DataConversion: 16 discrete states inside one HR"));
  Serial.println(F("--------------------------------------------------"));

  // 1) The process starts: three states are ON.
  states[ST_PUMP_RUNNING] = true;
  states[ST_VALVE_A_OPEN] = true;
  states[ST_REMOTE_CONTROL] = true;

  holdingRegister = DataConversion::mergeBoolsToUint16(states, ST_COUNT);
  Serial.println(F("\n1) Packed with mergeBoolsToUint16()"));
  printRegister(holdingRegister);

  // 2) A single state changes: the tank gets full.
  //    On the wire this is just the master writing the whole register, but on
  //    the device you only need to set one bit.
  holdingRegister = DataConversion::setBit(holdingRegister, ST_TANK_FULL);
  Serial.println(F("\n2) setBit(ST_TANK_FULL)"));
  printRegister(holdingRegister);

  // 3) Read one state without unpacking the whole word.
  Serial.print(F("\n3) readBit(ST_HIGH_TEMP) = "));
  Serial.println(DataConversion::readBit(holdingRegister, ST_HIGH_TEMP) ? "ON" : "OFF");

  // 4) The master writes a new value: an emergency stop arrives.
  holdingRegister = DataConversion::setBit(holdingRegister, ST_EMERGENCY_STOP);
  printRegister(holdingRegister);

  // 5) Unpack the whole register back into 16 independent states.
  DataConversion::splitUint16ToBools(holdingRegister, states, ST_COUNT);

  Serial.println(F("\n5) Unpacked with splitUint16ToBools():"));
  for (uint8_t i = 0; i < ST_COUNT; ++i)
  {
    Serial.print(F("   bit "));
    if (i < 10) Serial.print(' ');
    Serial.print(i);
    Serial.print(F("  "));
    Serial.print(stateName(i));
    Serial.println(states[i] ? F("  [ON]") : F("  [off]"));
  }

  // 6) Acknowledge the stop: clear the bit and continue.
  holdingRegister = DataConversion::clearBit(holdingRegister, ST_EMERGENCY_STOP);
  Serial.println(F("\n6) clearBit(ST_EMERGENCY_STOP)"));
  printRegister(holdingRegister);

  // 7) Toggle a state (maintenance mode on/off).
  holdingRegister = DataConversion::toggleBit(holdingRegister, ST_MAINTENANCE_MODE);
  Serial.println(F("\n7) toggleBit(ST_MAINTENANCE_MODE)"));
  printRegister(holdingRegister);

  Serial.println(F("\nDone."));
}

void loop()
{
  // Nothing to do here: in a real device you would update holdingRegister()
  // from the process and let the Modbus stack serve it as a holding register.
}
