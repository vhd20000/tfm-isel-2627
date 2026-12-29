/*
 *  === ESP32-C3 WiFi Direct Connection Test ===
 */

#include <Arduino.h>
#include <WiFiOSC.h>

#define PIN_BTN 0
#define PIN_LDR 1



// ================================================
// === Enums
enum DeviceState {
  WAITING,
  OPERATING,
};



// ================================================
// === Constants
// -- Serial config
const int BAUD = 115200;
const uint8_t STARTUP_DELAY_MS = 1000;
const uint16_t CONTINUOUS_SAMPLING_INTERVAL_MICROS = 1000;  // 1000 µs == 1ms <> 1kHz

// -- Communication config (WiFi / UDP / OSC)
const char SSID[] = "Vodafone-4375EE_2";
const char PASS[] = "u2q27skf8xFRTXkv";
const uint16_t UDP_PORT = 8888;
const char HOST[] = "192.168.1.250";
const uint16_t OSC_PORT = 6449;
char OSC_ADDRESS[] = "/slider";

// -- Circuit values
const uint16_t MAX_READ_VALUE = 4095;

// -- LDR thresholds
const size_t RAW_DATA_BYTES_SIZE = 2;

// -- Other params
const uint8_t VALUE_DECAY_RATE = 2;



// ================================================
// === Variables
// -- Setup flags
ConnectionStatus isDeviceConnected;
bool isBoardInitialized;
// -- State flags
DeviceState state;
uint32_t stateTimestamp;
// -- System components
WiFiOSC client;
// -- Sensor raw data
uint16_t rawData;
uint8_t data[RAW_DATA_BYTES_SIZE];
// -- Other flags
bool isBtnPressed = false;



// ================================================
// === Functions
void readLDR() {
  isBtnPressed = analogRead(PIN_BTN) == MAX_READ_VALUE;
  if (isBtnPressed) {
    rawData = analogRead(PIN_LDR);
  }
  else {
    // rawData = rawData > VALUE_DECAY_RATE ? rawData-VALUE_DECAY_RATE : 0;
    rawData = 0;
  }

  data[0] = (rawData >> 8) & 0xFF;
  data[1] = rawData & 0xFF;
}

void sendDataToHost() {
  client.sendOSCMessage(HOST, OSC_PORT, OSC_ADDRESS, data, RAW_DATA_BYTES_SIZE);
}

// DEBUG METHODs
void printDeviceSetupResult() {
  Serial.println();
  // -- Comms check msg
  Serial.print( "are comms setup ? ");
  if (isDeviceConnected == ConnectionStatus::SUCCESS) {
    Serial.println( "YES" );
  } else {
    Serial.print("No (Error: " ); Serial.print( (uint8_t)isDeviceConnected ); Serial.println( ")" );
  }
}

void printData() {
  Serial.print(data[2]); Serial.print(" "); Serial.print(data[3]); Serial.print("  ("); Serial.print(rawData); Serial.println(")");
}



// ================================================
// === Main cycle
void run() {
  switch (state) {
    case WAITING:
      if (micros() - stateTimestamp >= CONTINUOUS_SAMPLING_INTERVAL_MICROS) {
        state = OPERATING;
      }
      break;

    case OPERATING:
      readLDR();
      sendDataToHost();
      stateTimestamp = micros();
      state = WAITING;
      break;
  }
}



// ================================================
// === Loops
void setup() {
  // -- Start up device
  Serial.begin(BAUD);
  pinMode(PIN_BTN, INPUT);
  isDeviceConnected = client.setupConnection(SSID, PASS, UDP_PORT);
  delay(STARTUP_DELAY_MS);

  // -- DEBUG
  printDeviceSetupResult();
}

int val = 0;
void loop() {
  run();
}
