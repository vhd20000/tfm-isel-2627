 /*
 * === Movement Data Plot Test ===
 *
 *   Reads raw sensor data and sends it via WiFi/UDP using OSC
 * to a Python server for visualization
 */

// -- Used Libraries
#include <Arduino.h>
#include <GY85.h>
#include <WiFiOSC.h>

// -- Super Mini (ESP32-C3) I2C pins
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
const uint16_t SAMPLE_INTERVAL_MICROS = 1000;  // 1000 µs == 1ms <> 1kHz

// -- Communication config (WiFi / UDP / OSC)
const char SSID[] = "Vodafone-4375EE_2";
const char PASS[] = "u2q27skf8xFRTXkv";
const uint16_t UDP_PORT = 8888;
const char HOST[] = "192.168.1.250";
const uint16_t OSC_PORT = 6449;
char OSC_ADDRESS[] = "/device";

// -- Sensor data
const size_t RAW_DATA_SIZE = GY85::I2C_DATA_BYTES * GY85::SENSOR_COUNT;



// ================================================
// === Variables
// -- Device setup
bool isDeviceUp;

// -- State
DeviceState state;
uint32_t lastSampleTime;

// -- Components
GY85 imu;
WiFiOSC client;

// -- Sensor Data
uint8_t rawData[RAW_DATA_SIZE];



// ================================================
// === Functions
bool startDevice() {
  ConnectionStatus connection = client.setupConnection(SSID, PASS, UDP_PORT);
  if (connection != ConnectionStatus::SUCCESS) {
    Serial.print("Connection to "); Serial.print(SSID); Serial.println(" failed");
    return false;
  }

  imu.setupBoardSensors(PIN_SDA, PIN_SCL, I2CClockMode::FAST);
  if (!imu.isBoardInitialized()) {
    Serial.println("GY-85 initialization failed");
    return false;
  }

  Serial.print("Established connection to "); Serial.println(SSID);
  Serial.println("GY-85 ready, sending Sensor Data to");
  Serial.print("Receiver: "); Serial.print(HOST); Serial.print(":"); Serial.println(OSC_PORT);
  return true;
}

bool readSensorData() {
  // Payload - accelerometer [0..5], gyroscope [6..11], magnetometer [12..17]
  bool accOK = imu.readAccelerometerRaw(&rawData[0]);
  bool gyroOK = imu.readGyroscopeRaw(&rawData[6]);
  bool magOK = imu.readMagnetometerRaw(&rawData[12]);
  return accOK && gyroOK && magOK;
}



// ================================================
// === Main cycle
void run() {
  switch (state) {
    case WAITING:
      if (micros() - lastSampleTime >= SAMPLE_INTERVAL_MICROS) {
        state = OPERATING;
      }
      break;

    case OPERATING:
      readSensorData();
      client.sendOSCMessage(HOST, OSC_PORT, OSC_ADDRESS, rawData, RAW_DATA_SIZE);
      lastSampleTime = micros();
      state = WAITING;
      break;
  }
}



// ================================================
// === Loops
void setup() {
  Serial.begin(BAUD);
  isDeviceUp = startDevice();
  delay(STARTUP_DELAY_MS);
}

void loop() {
  if (!isDeviceUp) {
    return;
  }

  run();
}
