/*
 *  === ESP32-C3 WiFi Direct Connection Test ===
 */

#include <Arduino.h>
#include <WiFi.h>
#include <OSCMessage.h>
#include <Wire.h>

#define PIN_SDA 8
#define PIN_SCL 9


// === Constants
// -- Serial config
const int BAUD = 115200;
const uint8_t SERIAL_STARTUP_DELAY_MS = 10;

// -- Wifi config
const char SSID[] = "Vodafone-4375EE_2";
const char PASS[] = "u2q27skf8xFRTXkv";
const uint16_t MAX_NETWORK_CONNECTION_TRIES = 360;
const uint16_t TIME_BETWEEN_CONNECT_TRIES_MS = 500;
constexpr uint8_t WIFI_DISCONNECT_DELAY_MS = 100;

// -- Network config
const char HOST[] = "192.168.1.250";
const uint16_t UDP_PORT = 8888;

// -- OSC config
const uint16_t OSC_PORT = 6449;
char OSC_ADDRESS[] = "/instrument/gy85";
const size_t SENSOR_DATA_COUNT = 9;
const uint16_t SEND_INTERVAL_MS = 20;  // 50Hz

// -- I2C configuration
const uint32_t SENSOR_CLOCK_FREQ = 100000;
const size_t SENSOR_REGISTER_BLOCK_SIZE = 6;
const uint16_t SENSOR_STARTUP_DELAY_MS = 100;

// -- I2C addressess and registers
// ADXL345 (Accelerometer)
const uint8_t ACCEL_ADDRESS = 0x53;
const uint8_t ACCEL_REG_POWER_CTL = 0x2D;
const uint8_t ACCEL_POWER_CTL_VALUE = 0x08;
const uint8_t ACCEL_REG_DATA_START = 0x32;

// ITG3200/ITG3205 (Gyroscope)
const uint8_t GYRO_ADDRESS = 0x68;
constexpr uint8_t GYRO_REG_PWR_MGM = 0x3E;
constexpr uint8_t GYRO_PWR_MGM_VALUE = 0x00;
constexpr uint8_t GYRO_REG_SMPLRT_DIV = 0x15;
constexpr uint8_t GYRO_SMPLRT_DIV_VALUE = 0x07;
constexpr uint8_t GYRO_REG_DLPF_FS = 0x16;
constexpr uint8_t GYRO_DLPF_FS_VALUE = 0x1B;
constexpr uint8_t GYRO_REG_DATA_START = 0x1D;

// HMC5883L (Magnetometer)
const uint8_t MAG_ADDRESS = 0x1E;
constexpr uint8_t MAG_REG_CONFIG_A = 0x00;
constexpr uint8_t MAG_CONFIG_A_VALUE = 0x70;
constexpr uint8_t MAG_REG_CONFIG_B = 0x01;
constexpr uint8_t MAG_CONFIG_B_VALUE = 0x20;
constexpr uint8_t MAG_REG_MODE = 0x02;
constexpr uint8_t MAG_CONTINUOUS_MODE_VALUE = 0x00;
constexpr uint8_t MAG_REG_DATA_START = 0x03;


// === Variables
bool isConnectedToNetwork = false;
bool isConnectedToHost = false;
NetworkClient client;
WiFiUDP udp;


// === Connection
// -- Wi-Fi
bool connectToNetwork(const char ssid[], const char pass[]) {
  // Set WiFi to station mode and disconnect from an AP if it was previously connected
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(WIFI_DISCONNECT_DELAY_MS);

  // Connect to Wi-Fi network
  Serial.print("Connecting to "); Serial.println(ssid);
  WiFi.begin(ssid, pass);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);

  // Wait until connection is established, stop if MAX_NETWORK_CONNECTION_TRIES is exceeded
  int retryCount = 0;
  while (WiFi.status() != WL_CONNECTED) {
    if (retryCount > MAX_NETWORK_CONNECTION_TRIES) {
      Serial.print("Unable to connect to "); Serial.println(ssid);
      Serial.println("Please try again");
      return false;
    }

    delay(TIME_BETWEEN_CONNECT_TRIES_MS);
    Serial.print(".");
    retryCount++;
  }

  // Connection successful
  Serial.println("");
  Serial.println("WiFi connected.");
  Serial.print("Device IP address: "); Serial.println(WiFi.localIP());
  return true;
}

// -- UDP
bool initUdp() {
  if (udp.begin(UDP_PORT) == 0) {
    Serial.println("Failed to initialize UDP");
    Serial.println("Please try again");
    return false;
  }

  Serial.println("UDP initialized");
  return true;
}

// -- OSC
void sendOSCMessage(char msgAddress[], int16_t data[], size_t count) {
  // Build OSC message
  OSCMessage msg(msgAddress);
  for (int i = 0; i < count; i++) {
    msg.add(data[i]);
  }
  
  // Send one UDP datagram to ChucK
  if (udp.beginPacket(HOST, OSC_PORT)) {
    msg.send(udp);

    if (udp.endPacket() == 0) {
      Serial.println("UDP send failed");
    }

    Serial.println("Successfully sent data!!");
  }

  // Release msg allocated memory
  msg.empty();
}


// === GY-85 Sensor functions
void setupSensor() {
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(SENSOR_CLOCK_FREQ);

  // Initialize accelerometer
  writeRegister(ACCEL_ADDRESS, ACCEL_REG_POWER_CTL, ACCEL_POWER_CTL_VALUE);

  // Initialize gyroscope
  writeRegister(GYRO_ADDRESS, GYRO_REG_PWR_MGM, GYRO_PWR_MGM_VALUE);
  writeRegister(GYRO_ADDRESS, GYRO_REG_SMPLRT_DIV, GYRO_SMPLRT_DIV_VALUE);
  writeRegister(GYRO_ADDRESS, GYRO_REG_DLPF_FS, GYRO_DLPF_FS_VALUE);

  // Initialize magnetometer
  writeRegister(MAG_ADDRESS, MAG_REG_CONFIG_A, MAG_CONFIG_A_VALUE);
  writeRegister(MAG_ADDRESS, MAG_REG_CONFIG_B, MAG_CONFIG_B_VALUE);
  writeRegister(MAG_ADDRESS, MAG_REG_MODE, MAG_CONTINUOUS_MODE_VALUE);
}

// Write one register
bool writeRegister(uint8_t address, uint8_t reg, uint8_t value) {
  Wire.beginTransmission(address);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

// Read consecutive registers
bool readRegisters(uint8_t address, uint8_t reg, uint8_t* data, size_t length) {
  Wire.beginTransmission(address);
  Wire.write(reg);

  if (Wire.endTransmission(false) != 0) {
    return false;
  }

  if (Wire.requestFrom(address, length) != length) {
    return false;
  }

  for (size_t i = 0; i < length; i++) {
    data[i] = Wire.read();
  }

  return true;
}

// Combine bytes in little-endian order (for accelerometer)
int16_t littleEndian(uint8_t low, uint8_t high) {
  return (int16_t)((uint16_t)high << 8 | low);
}

// Combine bytes in big-endian order (gyroscope and magnetometer)
int16_t bigEndian(uint8_t high, uint8_t low) {
  return (int16_t)((uint16_t)high << 8 | low);
}

bool readSensorData(int16_t data[SENSOR_DATA_COUNT]) {
  uint8_t rawData[SENSOR_REGISTER_BLOCK_SIZE];
  bool accOk = false;
  bool gyroOk = false;
  bool magOk = false;

  // Accelerometer
  if (readRegisters(ACCEL_ADDRESS, ACCEL_REG_DATA_START, rawData, SENSOR_REGISTER_BLOCK_SIZE)) {
    int16_t ax = littleEndian(rawData[0], rawData[1]);
    int16_t ay = littleEndian(rawData[2], rawData[3]);
    int16_t az = littleEndian(rawData[4], rawData[5]);
    data[0] = ax; data[1] = ay; data[2] = az;
    accOk = true;
  }

  // Gyroscope
  if (readRegisters(GYRO_ADDRESS, GYRO_REG_DATA_START, rawData, SENSOR_REGISTER_BLOCK_SIZE)) {
    int16_t gx = bigEndian(rawData[0], rawData[1]);
    int16_t gy = bigEndian(rawData[2], rawData[3]);
    int16_t gz = bigEndian(rawData[4], rawData[5]);
    data[3] = gx; data[4] = gy; data[5] = gz;
    gyroOk = true;
  }

  // Magnetometer (register order is X, Z, Y)
  if (readRegisters(MAG_ADDRESS, MAG_REG_DATA_START, rawData, SENSOR_REGISTER_BLOCK_SIZE)) {
    int16_t mx = bigEndian(rawData[0], rawData[1]);
    int16_t mz = bigEndian(rawData[2], rawData[3]);
    int16_t my = bigEndian(rawData[4], rawData[5]);
    data[6] = mx; data[7] = mz; data[8] = my;
    magOk = true;
  }

  return accOk && gyroOk && magOk;
}


// === Main cycle
void run() {
  int16_t sensorData[SENSOR_DATA_COUNT];
  if(readSensorData(sensorData)) {
    sendOSCMessage(OSC_ADDRESS, sensorData, SENSOR_DATA_COUNT);
  }
  else {
    Serial.println("Sensor read failed, skipping OSC message");
  }
  delay(SEND_INTERVAL_MS);
}


// === Loops
void setup() {
  Serial.begin(BAUD);
  delay(SERIAL_STARTUP_DELAY_MS);
  
  // Handle connection
  isConnectedToNetwork = connectToNetwork(SSID, PASS);
  isConnectedToHost = initUdp();

  // Setup sensor reading
  setupSensor();
  delay(SENSOR_STARTUP_DELAY_MS);
}

void loop() {
  if (!isConnectedToNetwork || !isConnectedToHost) {
    while(true);
  }

  run();
}
