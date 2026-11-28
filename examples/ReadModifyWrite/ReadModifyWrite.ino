#include <Arduino.h>
#ifdef ESP8266
#include <ESP8266WiFi.h>
#else // ESP32
#include <WiFi.h>
#endif
#include <ModbusIP_ESP8266.h>
#include <DataConversion.h>

/*
  DataConversion Example - Read, modify, write a holding register

  Modbus has no function to write a single bit of a holding register: a HR is
  always written as a whole 16-bit word. So, to change one of the 16 states
  kept in a register (or the value of a 32-bit variable), the master must:

      1. READ   the register            (FC 03)
      2. modify the copy in memory      (setBit / clearBit / toggleBit)
      3. WRITE  the whole register back (FC 06 or FC 16)

  Skipping step 1 loses the states that changed in the meantime, and writing
  a register that another device also owns can silently overwrite its data.
  The rule is: only one side owns each register. If the master needs to
  change a bit, it must read first.

  This sketch is a Modbus TCP master that alternates one bit of a remote
  device every few seconds. It needs an ESP8266 or ESP32 and a slave on the
  network. Set the WiFi credentials and the slave address below.
*/

// ---------------------------------------------------------------------------
// Configuration
// ---------------------------------------------------------------------------
const char *WIFI_SSID = "SSID";
const char *WIFI_PASSWORD = "PASSWORD";

IPAddress remote(192, 168, 30, 13); // Modbus slave address
const uint16_t REGISTER = 100;      // holding register to read/modify/write
const uint8_t STATE_BIT = 3;        // which of the 16 states we toggle
const unsigned long INTERVAL_MS = 5000;
const unsigned long REPLY_TIMEOUT_MS = 5000; // no quedarse esperando para siempre

// ---------------------------------------------------------------------------
ModbusIP mb;

enum Step
{
  STEP_IDLE,
  STEP_READING,
  STEP_WRITING
};

Step step = STEP_IDLE;
unsigned long lastAction = 0;
unsigned long requestSent = 0;

uint16_t registerValue = 0; // what we read from the slave
uint16_t newValue = 0;      // what we write back (old value + our change)

volatile bool readDone = false;
volatile bool writeDone = false;
volatile bool failed = false;

bool cbRead(Modbus::ResultCode event, uint16_t transactionId, void *data)
{
  (void)transactionId;
  (void)data;
  if (event == Modbus::EX_SUCCESS)
  {
    readDone = true;
  }
  else
  {
    failed = true;
    Serial.printf("read failed, result: 0x%02X\n", event);
  }
  return true;
}

bool cbWrite(Modbus::ResultCode event, uint16_t transactionId, void *data)
{
  (void)transactionId;
  (void)data;
  if (event == Modbus::EX_SUCCESS)
  {
    writeDone = true;
  }
  else
  {
    failed = true;
    Serial.printf("write failed, result: 0x%02X\n", event);
  }
  return true;
}

void printStates(uint16_t value)
{
  Serial.print(F("  HR 0b"));
  for (int8_t bit = 15; bit >= 0; --bit)
  {
    Serial.print(DataConversion::readBit(value, bit) ? 1 : 0);
  }
  Serial.print(F("  0x"));
  Serial.println(value, HEX);
}

void setup()
{
  Serial.begin(115200);
  delay(200);

  Serial.println(F("DataConversion: read -> modify -> write"));
  Serial.println(F("---------------------------------------"));

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print(F("Connecting to WiFi"));
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print('.');
  }
  Serial.println();
  Serial.print(F("Local IP: "));
  Serial.println(WiFi.localIP());

  mb.client(); // this device is the master
}

void loop()
{
  mb.task(); // always run the Modbus stack

  switch (step)
  {
  case STEP_IDLE:
    if (millis() - lastAction < INTERVAL_MS)
    {
      return;
    }
    lastAction = millis();

    if (!mb.isConnected(remote))
    {
      mb.connect(remote);
      return;
    }

    // STEP 1: read the whole register before touching it.
    readDone = false;
    failed = false;
    // readHreg() returns the transaction id, or 0 if the request was rejected
    // (for example, no free transaction slot). Without a transaction there is
    // no callback, so waiting for one would hang.
    if (mb.readHreg(remote, REGISTER, &registerValue, 1, cbRead) == 0)
    {
      Serial.println(F("read request rejected by the stack"));
      step = STEP_IDLE;
      break;
    }
    requestSent = millis();
    step = STEP_READING;
    break;

  case STEP_READING:
    if (!readDone && !failed)
    {
      if (millis() - requestSent > REPLY_TIMEOUT_MS)
      {
        Serial.println(F("read timed out"));
        mb.dropTransactions();
        step = STEP_IDLE;
      }
      return; // still waiting
    }
    if (failed)
    {
      step = STEP_IDLE;
      return;
    }

    // STEP 2: modify a copy in memory. The other 15 states are preserved
    // because we start from the value we just read.
    newValue = DataConversion::toggleBit(registerValue, STATE_BIT);

    Serial.print(F("\nRead     "));
    printStates(registerValue);
    Serial.print(F("Modified "));
    printStates(newValue);

    // STEP 3: write the whole register back.
    writeDone = false;
    failed = false;
    if (mb.writeHreg(remote, REGISTER, newValue, cbWrite) == 0)
    {
      Serial.println(F("write request rejected by the stack"));
      step = STEP_IDLE;
      break;
    }
    requestSent = millis();
    step = STEP_WRITING;
    break;

  case STEP_WRITING:
    if (!writeDone && !failed)
    {
      if (millis() - requestSent > REPLY_TIMEOUT_MS)
      {
        Serial.println(F("write timed out"));
        mb.dropTransactions();
        step = STEP_IDLE;
      }
      return; // still waiting
    }
    if (writeDone)
    {
      Serial.println(F("Written back."));
    }
    step = STEP_IDLE;
    break;
  }
}
