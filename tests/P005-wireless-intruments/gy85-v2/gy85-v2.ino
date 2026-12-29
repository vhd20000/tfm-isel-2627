/*
 *  === ??? ===
 */

#include <Arduino.h>
#include <GY85.h>
#include <WiFiOSC.h>

#define PIN_AINT1 0
#define PIN_GINT  1
#define PIN_MDRDY 3
#define PIN_SDA   8
#define PIN_SCL   9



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
const char SSID[] = "Z Flip7 de Vitor";
const char PASS[] = "vfkhhzdr9k3dwiv";
const uint16_t UDP_PORT = 8888;
const char HOST[] = "10.23.179.150";
const uint16_t OSC_PORT = 6449;
char OSC_ADDRESS[] = "/gy85v2";

// -- Sensor data
const size_t SENSOR_RAW_DATA_SIZE = GY85::I2C_DATA_BYTES * GY85::SENSOR_COUNT;



// ================================================
// === Variables
// -- Setup flags
ConnectionStatus isDeviceConnected;
bool isBoardInitialized;
// -- State flags
DeviceState state;
uint32_t stateTimestamp;
// -- System components
GY85 imu;
WiFiOSC client;
// -- Sensor raw data
uint8_t rawData[SENSOR_RAW_DATA_SIZE];



// ================================================
// === Functions
void readDataFromBoardSensors() {
  // Accelerometer: 0-5  /  Gyroscope: 6-11  /  Magnetometer: 12-17
  imu.readAccelerometerRaw(&rawData[0]);
  imu.readGyroscopeRaw(&rawData[6]);
  imu.readMagnetometerRaw(&rawData[12]);
}

void sendSensorDataToHost() {
  client.sendOSCMessage(HOST, OSC_PORT, OSC_ADDRESS, rawData, SENSOR_RAW_DATA_SIZE);
}

// DEBUG METHOD
void printDeviceSetupResult() {
  Serial.println();
  // -- Comms check msg
  Serial.print( "are comms setup ? ");
  if (isDeviceConnected == ConnectionStatus::SUCCESS) {
    Serial.println( "YES" );
  } else {
    Serial.print("No (Error: " ); Serial.print( (uint8_t)isDeviceConnected ); Serial.println( ")" );
  }
  
  // -- Sensor board check msg
  Serial.print( "are GY85 sensors up ? "); Serial.println( isBoardInitialized ? "YES" : "No" );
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
      readDataFromBoardSensors();
      sendSensorDataToHost();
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
  isDeviceConnected = client.setupConnection(SSID, PASS, UDP_PORT);
  imu.setupBoardSensors(PIN_SDA, PIN_SCL, I2CClockMode::FAST);
  isBoardInitialized = imu.isBoardInitialized();
  delay(STARTUP_DELAY_MS);

  printDeviceSetupResult();
}

uint32_t t0, t1;
int count = 0;
bool end = false;
bool print = false;
uint8_t results[1];
void loop() {
  // -- NORMAL OPERATION
  run();

  // -- DEBUG OPERATION CYCLE
  // if (end) {
  //   return;
  // }

  // if (print) {
  //   for (int i = 0; i < 1; i++) {
  //     Serial.println(results[i]);
  //   }
  //   end = true;
  //   return;
  // }

  // switch (state) {
  //   case WAITING:
  //     if (micros() - stateTimestamp >= CONTINUOUS_SAMPLING_INTERVAL_MICROS) {
  //       state = OPERATING;
  //     }
  //     break;

  //   case OPERATING:
  //     // -- Read data from sensors
  //     // t0 = micros();
  //     readDataFromBoardSensors();
  //     // t1 = micros();
  //     // -- Send data to host
  //     // t0 = micros();
  //     sendSensorDataToHost();
  //     // t1 = micros();
  //     // results[count++] = t1 - t0;

  //     stateTimestamp = micros();
  //     state = WAITING;
  //     break;
  // }
  // print = count == 1;
}
