/*
 *  === GY-85 PERFORMANCE TESTS ===
 */



// short    (16bits == 2bytes) -> -32.768 <> 32.768
// long     (32bits == 4bytes) -> -2,147,483,648 <> 2,147,483,648
// unsigned -> use only positive values
// float    -> floating point nums
// ---
// uint8_t  (8bits  == 1bytes) -> 0 <> 255
// uint16_t (16bits == 2bytes) -> 0 <> 65.535
// uint32_t (32bits == 4bytes) -> 0 <> 4.294.967.295



#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
// -----------
#define PIN_SDA 8
#define PIN_SCL 9



// ================================================
// === Enums
enum I2CClockMode {
  STANDARD = 100000,
  FAST = 400000
};

enum DeviceState {
    WAITING,
    READING
};



// ================================================
// === Constants
// -- General
const uint32_t BAUD = 115200;
const uint16_t SYSTEM_STARTUP_DELAY_MS = 1000;
const size_t I2C_DATA_BYTES = 6;                  // Raw data buffer size (6 bytes, 2 bytes for each coord [X, Y, Z] -> 2x3 = 6)
const uint16_t CONTINUOUS_SAMPLING_INTERVAL_MICROS = 1000;   // 1000 µs == 1ms <> 1kHz

// -- I2C addressess and registers
// Accelerometer (ADXL345)
const uint8_t ACC_ADDRESS = 0x53;                 // Accelerometer I2C address
const uint8_t ACC_POWER_CTL = 0x2D;               // Accelerometer Power Management Register (CTL = Control?)
const uint8_t ACC_POWER_CONFIG = 0x08;            // Accelerometer Power Configuration; to setup the accelerometer in Measure mode turn on 3rd bit in Power Management (0000 1000 -> 8 -> 0x08)
const uint8_t ACC_BW_RATE = 0x2C;                 // Accelerometer Data rate and power mode control
const uint8_t ACC_ODR_800_HZ = 0x0D;              // To change the data rate change the 0-3 bits on BW_RATE (800Hz rate code is 1101 -> 13 -> 0x0D)
const uint8_t ACC_DATA_FORMAT = 0x31;             // Accelerometer data format register
const uint8_t ACC_DATA_CONFIG = 0x00;             // Used format for the Accelerometer data (FULL_RES = 0 -> use default 10-bit precision; Justify = 0 -> right-justified values; Range bits = 0 -> use a 2g range)
const uint8_t ACC_DATA_ADDRESSES_START = 0x32;    // Accelerometer 1st Data Address - DATAX0; Data addresses go from 0x32 to 0x37 (each coord has 2 data addresses; on the registers the axis are ordered as XYZ)
const float ACC_2G_RANGE_SCALE_FACTOR_G = 0.0039; // Accelerometer scale factor for 2g range (datasheet specifies a factor of 3.9mg = 0.0039g <> 4/1024 <> 4/2**10)

// Gyroscope (ITG3200/ITG3205)
const uint8_t GYRO_ADDRESS = 0x68;                // Gyroscope I2C address
const uint8_t GYRO_PWR_MGM = 0x3E;                // Gyroscope Power Management Register
const uint8_t GYRO_PWR_CONFIG = 0x01;             // Gyroscope Power Configuration; on the datasheet it recommends to use one of the gyro axis as the clock reference, due to a stability improvement (the internal oscilators are too sensitive)
const uint8_t GYRO_SMPLRT_DIV = 0x15;             // Gyroscope Sample Rate Divider; the sample rate is calculated through this formula <> F_sample = F_internal / (divider + 1); in this register it is defined the value for the "divider"
const uint8_t GYRO_SMPLRT_DIV_CONFIG = 0x00;      // Gyroscope SRD configuration; will use a divider of "0", internally is the same as using the internal sample rate as is
const uint8_t GYRO_DLPF_FS = 0x16;                // Gyroscope Digital Low Pass Filter / Full Scale Configuration; datasheet specifies this configuration is compound of two parts/values, FS_SEL (2bits) and DLPF_CFG (3bits)
const uint8_t GYRO_DLPF_FS_CONFIG = 0x1B;         // Gyroscope DLPF / FS configuration; the datasheet specifies a setting of FS_SEL=3; for a 1kHz of sample rate with a somewhat low pass filter (98Hz) the config is DLPF_CFG=2
const uint8_t GYRO_DATA_ADDRESSES_START = 0x1D;   // Gyroscope 1st Data Address - GYRO_XOUT_H; Data addresses go from 0x1D to 0x22 (each coord has 2 data addresses; on the registers the axis are ordered as XYZ)
const float GYRO_SCALE_FACTOR_LSB = 0.0696;       // Gyroscope Sensitivity Scale Factor; this value is defined on the datasheet, specifying a 14.375 LSB per °/s; the formula for the convertion is: rawValue / FACTOR <~> rawValue * (1/FACTOR); 1/FACTOR == 1/14.375 == ~0.0696

// Magnetometer (HMC5883L)
const uint8_t MAG_ADDRESS = 0x1E;                 // Magnetometer I2C address
const uint8_t MAG_CONFIG_A = 0x00;                // Magnetometer Configuration A (data output rate and measurement configurations) Register
const uint8_t MAG_CONFIG_A_CONFIG = 0x78;         // Magnetometer CONFIG_A setting; this is a 8bits config where bits 0-1 are for Measurement (MS=0), 2-4 for data output rate (DOR=6 <> 75Hz), 5-6 for num samples averaged (MA=3; for "8", that is the default) and 7 must be kept clear (01111000 <> 0x78)
const uint8_t MAG_REGISTER_MODE = 0x02;           // Magnetometer Register mode
const uint8_t MAG_CONTINUOUS_MODE = 0x00;         // Following the datasheet, to setup the magnetometer in continuous read mode the REGISTER_MODE register needs to be set at 00000000 <> 0x00 (the default is 0x01 -> Single read mode; after a read the gyroscope is set on Sleep mode) 
const uint8_t MAG_DATA_ADDRESSES_START = 0x03;    // Magnetometer 1st Data Address - Data Output X MSB Register; Data addresses go from 0x03 to 0x08 (each coord has 2 data addresses; on the registers the axis are ordered as XZY)
const float MAG_SCALE_FACTOR_MG_LSB = 0.92;       // Magnetometer Scale Factor; since the read values are kept on the default setting, the datasheet recommends apply a Gain value of 1090 to the output (ranges from -2048 to 2047); the resulting scale factor is calculated through this equation: 1000 mG / 1090 LSB = ~0.92 mG/LSB



// ================================================
// === Variables
uint8_t rawDataBuffer[I2C_DATA_BYTES];
uint8_t accRawData[I2C_DATA_BYTES];
uint8_t gyroRawData[I2C_DATA_BYTES];
uint8_t magRawData[I2C_DATA_BYTES];
float accXyz[3];
float gyroXyz[3];
float magXyz[3];
DeviceState state = WAITING;
unsigned long stateTimestamp = 0;



// ================================================
// === I2C
// -- Sensors configuration
void setupSensorsBoard(I2CClockMode clockFreq = I2CClockMode::STANDARD) {
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(clockFreq);

  configAccelerometer();
  configGyroscope();
  configMagnetometer();
}

void configAccelerometer() {
  // Setup accelerometer in Measure Mode
  Wire.beginTransmission(ACC_ADDRESS);
  Wire.write(ACC_POWER_CTL);
  Wire.write(ACC_POWER_CONFIG);
  Wire.endTransmission(); // This returns a byte (0-5); 0 is success, others are errors 
  
  // Setup accelerometer ODR (800Hz)
  Wire.beginTransmission(ACC_ADDRESS);
  Wire.write(ACC_BW_RATE);
  Wire.write(ACC_ODR_800_HZ);
  Wire.endTransmission(); // This returns a byte (0-5); 0 is success, others are errors

  // Setup accelerometer data format (data in 10-bits mode in a 2g range)
  Wire.beginTransmission(ACC_ADDRESS);
  Wire.write(ACC_DATA_FORMAT);
  Wire.write(ACC_DATA_CONFIG);
  Wire.endTransmission();
}

void configGyroscope() {
  // Setup gyroscope internal clock source (X-axis as reference)
  Wire.beginTransmission(GYRO_ADDRESS);
  Wire.write(GYRO_PWR_MGM);
  Wire.write(GYRO_PWR_CONFIG);
  Wire.endTransmission(); 
  
  // Setup gyroscope sample rate divider (0- use device internal sample rate)
  Wire.beginTransmission(GYRO_ADDRESS);
  Wire.write(GYRO_SMPLRT_DIV);
  Wire.write(GYRO_SMPLRT_DIV_CONFIG);
  Wire.endTransmission();

  // Setup gyroscope sample rate and low-pass filter (1kHz w/ 98Hz filter)
  Wire.beginTransmission(GYRO_ADDRESS);
  Wire.write(GYRO_DLPF_FS);
  Wire.write(GYRO_DLPF_FS_CONFIG);
  Wire.endTransmission();
}

void configMagnetometer() {
  // Setup magnetometer Data Output Rate and Measurement configs
  Wire.beginTransmission(MAG_ADDRESS);
  Wire.write(MAG_CONFIG_A);
  Wire.write(MAG_CONFIG_A_CONFIG);
  Wire.endTransmission(); 
  
  // Setup magnetometer in Continuous data read mode
  Wire.beginTransmission(MAG_ADDRESS);
  Wire.write(MAG_REGISTER_MODE);
  Wire.write(MAG_CONTINUOUS_MODE);
  Wire.endTransmission();
}

// -- Read sensors data (continuous mode)

bool getSensorRawData_old(uint8_t device, uint8_t address, size_t bufferSize, uint8_t buffer[]) {
  // Access data address from device
  Wire.beginTransmission(device);
  Wire.write(address);
  Wire.endTransmission();

  // Request N bytes (bufferSize) from peripheral device; the available
  // bytes may be less than requested, if so cancel operation
  if (Wire.requestFrom(device, bufferSize) != bufferSize) {
    return false;
  }

  // Read raw data from peripheral device
  int i = 0;
  while (Wire.available()) {
    buffer[i] = Wire.read();
    i++;
  }
  return true;
}

bool getSensorRawData(uint8_t device, uint8_t address, size_t bufferSize, uint8_t buffer[]) {
  // Access data address from device
  Wire.beginTransmission(device);
  Wire.write(address);
  Wire.endTransmission(false);

  // Request N bytes (bufferSize) from peripheral device; the available
  // bytes may be less than requested, if so cancel operation
  if (Wire.requestFrom(device, bufferSize) != bufferSize) {
    return false;
  }

  // Read raw data from peripheral device
  for (int i = 0; i < bufferSize; i++) {
    buffer[i] = Wire.read();
  }
  return true;
}

// > Accelerometer
bool readAccelerometerRaw(uint8_t rawData[]) {
  return getSensorRawData(ACC_ADDRESS, ACC_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawData);
}

void processAccelerometerData(uint8_t rawData[], float data[], float scaleFactor) {
  // DEBUG METHOD - data processed to XYZ format, in g's
  data[0] = ((int16_t)(rawData[1] << 8) | rawData[0]) * scaleFactor;
  data[1] = ((int16_t)(rawData[3] << 8) | rawData[2]) * scaleFactor;
  data[2] = ((int16_t)(rawData[5] << 8) | rawData[4]) * scaleFactor;
}

void readAccelerometer(float xyz[]) {
  if (!readAccelerometerRaw(accRawData)) {
    return;
  }
  processAccelerometerData(accRawData, xyz, ACC_2G_RANGE_SCALE_FACTOR_G);
}

void readAccelerometer_old(float xyz[3], float scaleFactor = -1.0) {
  if (!getSensorRawData_old(ACC_ADDRESS, ACC_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawDataBuffer)) {
    return;
  }

  // Process raw data (join bytes of each axis and multiply by scaling factor)
  xyz[0] = ((int16_t)(rawDataBuffer[1] << 8) | rawDataBuffer[0]) * (scaleFactor > 0 ? scaleFactor : 1);
  xyz[1] = ((int16_t)(rawDataBuffer[3] << 8) | rawDataBuffer[2]) * (scaleFactor > 0 ? scaleFactor : 1);
  xyz[2] = ((int16_t)(rawDataBuffer[5] << 8) | rawDataBuffer[4]) * (scaleFactor > 0 ? scaleFactor : 1);
}

// > Gyroscope
bool readGyroscopeRaw(uint8_t rawData[]) {
  return getSensorRawData(GYRO_ADDRESS, GYRO_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawData);
}

void processGyroscopeData(uint8_t rawData[], float data[], float scaleFactor) {
  // DEBUG METHOD - data processed to XYZ format, in DEG/s
  data[0] = ((int16_t)(rawData[0] << 8) | rawData[1]) * scaleFactor;
  data[1] = ((int16_t)(rawData[2] << 8) | rawData[3]) * scaleFactor;
  data[2] = ((int16_t)(rawData[4] << 8) | rawData[5]) * scaleFactor;
}

void readGyroscope(float xyz[]) {
  if(!readGyroscopeRaw(gyroRawData)) {
    return;
  }
  processGyroscopeData(gyroRawData, xyz, GYRO_SCALE_FACTOR_LSB);
}

void readGyroscope_old(float xyz[3], float scaleFactor = -1.0) {
  if (!getSensorRawData_old(GYRO_ADDRESS, GYRO_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawDataBuffer)) {
    return;
  }

  // Process raw data (join bytes of each axis)
  xyz[0] = ((int16_t)(rawDataBuffer[0] << 8) | rawDataBuffer[1]) / (scaleFactor > 0 ? scaleFactor : 1);
  xyz[1] = ((int16_t)(rawDataBuffer[2] << 8) | rawDataBuffer[3]) / (scaleFactor > 0 ? scaleFactor : 1);
  xyz[2] = ((int16_t)(rawDataBuffer[4] << 8) | rawDataBuffer[5]) / (scaleFactor > 0 ? scaleFactor : 1);
}

// > Magnetometer
bool readMagnetometerRaw(uint8_t rawData[]) {
  return getSensorRawData(MAG_ADDRESS, MAG_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawData);
}

void processMagnetometerData(uint8_t rawData[], float data[], float scaleFactor) {
  // DEBUG METHOD - data processed to XYZ format, in mG/LSb
  data[0] = ((int16_t)(rawData[0] << 8) | rawData[1]) * scaleFactor;
  data[1] = ((int16_t)(rawData[4] << 8) | rawData[5]) * scaleFactor;
  data[2] = ((int16_t)(rawData[2] << 8) | rawData[3]) * scaleFactor;
}

void readMagnetometer(float xyz[]) {
  if(!readMagnetometerRaw(magRawData)) {
    return;
  }
  processMagnetometerData(magRawData, magXyz, MAG_SCALE_FACTOR_MG_LSB);
}

void readMagnetometer_old(float xyz[3], float scaleFactor = -1.0) {
  if (!getSensorRawData_old(MAG_ADDRESS, MAG_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawDataBuffer)) {
    return;
  }

  // Process raw data (join bytes of each axis)
  xyz[0] = ((int16_t)(rawDataBuffer[0] << 8) | rawDataBuffer[1]) / (scaleFactor > 0 ? scaleFactor : 1);
  xyz[1] = ((int16_t)(rawDataBuffer[4] << 8) | rawDataBuffer[5]) / (scaleFactor > 0 ? scaleFactor : 1);
  xyz[2] = ((int16_t)(rawDataBuffer[2] << 8) | rawDataBuffer[3]) / (scaleFactor > 0 ? scaleFactor : 1);
}



// ================================================
// === Main cycle (example / reference)
void run_old() {
  switch (state) {
    case WAITING:
      if (micros() - stateTimestamp >= CONTINUOUS_SAMPLING_INTERVAL_MICROS) {
        state = READING;
      }
      break;

    case READING:
      readAccelerometer_old(accXyz, ACC_2G_RANGE_SCALE_FACTOR_G);
      readGyroscope_old(gyroXyz, GYRO_SCALE_FACTOR_LSB);
      readMagnetometer_old(magXyz, MAG_SCALE_FACTOR_MG_LSB);

      stateTimestamp = micros();
      state = WAITING;
      break;
  }
}

void run() {
  switch (state) {
    case WAITING:
      if (micros() - stateTimestamp >= CONTINUOUS_SAMPLING_INTERVAL_MICROS) {
        state = READING;
      }
      break;

    case READING:
      readAccelerometerRaw(accRawData);
      readGyroscopeRaw(gyroRawData);
      readMagnetometerRaw(magRawData);

      stateTimestamp = micros();
      state = WAITING;
      break;
  }
}



// ================================================
// === Test Suite
//  NOTES:
// 0. write description or notes about the tests (save everything on Basecamp and GitHub)
// 1. test run() w/ and w/o wifi  [gravação: ~1:00:49]
// 2. count time for each read function (save t0 to t3; print time -> t1-t0[readAcc], t2-t1[readGyro], t3-t2[readMag])  [gravação: ~1:00:00]
// 3. apply discussed optimization and redo test 2; see if there is any changes
// 4. test fifo mode (analyse); use the most recent data, for movement purpuse, to have the most recent info  about the movement
// 5. test interrupt mode (analyse)  [gravação: ~1h:06:13]

// Test A
void testAccelerometerReadPerformance(uint32_t result[], size_t numIter = 100) {
  uint32_t oldTimestamp, newTimestamp;
  for (int i = 0; i < numIter; i++) {
    oldTimestamp = micros();
    getSensorRawData_old(ACC_ADDRESS, ACC_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawDataBuffer);
    newTimestamp = micros();
    result[i] = newTimestamp - oldTimestamp;
  }
}

// Test F1
void testAccelerometerReadPerformanceOptimized(uint32_t result[], size_t numIter = 100) {
  uint32_t oldTimestamp, newTimestamp;
  for (int i = 0; i < numIter; i++) {
    oldTimestamp = micros();
    getSensorRawData(ACC_ADDRESS, ACC_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawDataBuffer);
    newTimestamp = micros();
    result[i] = newTimestamp - oldTimestamp;
  }
}

// Test B
void testGyroscopeReadPerformance(uint32_t result[], size_t numIter = 100) {
  uint32_t oldTimestamp, newTimestamp;
  for (int i = 0; i < numIter; i++) {
    oldTimestamp = micros();
    getSensorRawData_old(GYRO_ADDRESS, GYRO_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawDataBuffer);
    newTimestamp = micros();
    result[i] = newTimestamp - oldTimestamp;
  }
}

// Test F2
void testGyroscopeReadPerformanceOptimized(uint32_t result[], size_t numIter = 100) {
  uint32_t oldTimestamp, newTimestamp;
  for (int i = 0; i < numIter; i++) {
    oldTimestamp = micros();
    getSensorRawData(GYRO_ADDRESS, GYRO_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawDataBuffer);
    newTimestamp = micros();
    result[i] = newTimestamp - oldTimestamp;
  }
}

void testGyroscopeReadPerformanceOptimizedDetail(uint32_t result[], size_t numIter = 100) {
  uint32_t oldTimestamp, newTimestamp;
  for (int i = 0; i < numIter; i++) {
    oldTimestamp = micros();
    getSensorRawData(GYRO_ADDRESS, GYRO_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawDataBuffer);
    newTimestamp = micros();
    result[i] = newTimestamp - oldTimestamp;
  }
}

// Test C
void testMagnetometerReadPerformance(uint32_t result[], size_t numIter = 100) {
  uint32_t oldTimestamp, newTimestamp;
  for (int i = 0; i < numIter; i++) {
    oldTimestamp = micros();
    getSensorRawData_old(MAG_ADDRESS, MAG_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawDataBuffer);
    newTimestamp = micros();
    result[i] = newTimestamp - oldTimestamp;
  }
}

// Test F3
void testMagnetometerReadPerformanceOptimized(uint32_t result[], size_t numIter = 100) {
  uint32_t oldTimestamp, newTimestamp;
  for (int i = 0; i < numIter; i++) {
    oldTimestamp = micros();
    getSensorRawData(MAG_ADDRESS, MAG_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawDataBuffer);
    newTimestamp = micros();
    result[i] = newTimestamp - oldTimestamp;
  }
}

void testMagnetometerReadPerformanceOptimizedDetail(uint32_t result[], size_t numIter = 100) {
  uint32_t oldTimestamp, newTimestamp;
  for (int i = 0; i < numIter; i++) {
    oldTimestamp = micros();
    getSensorRawData(MAG_ADDRESS, MAG_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawDataBuffer);
    newTimestamp = micros();
    result[i] = newTimestamp - oldTimestamp;
  }
}

// Tests F1d, F2d, F3d (old code)
void testSensorReadPerformanceDetailed(long result[100][2], uint8_t device, uint8_t address, size_t bufferSize, uint8_t buffer[], size_t numIter = 100) {
  long t0, t1;
  bool requestResponse;
  for (int i = 0; i < numIter; i++) {
    // Measure data request time
    t0 = micros();
    Wire.beginTransmission(device);
    Wire.write(address);
    Wire.endTransmission();
    requestResponse = Wire.requestFrom(device, bufferSize) == bufferSize;
    result[i][0] = micros() - t0;

    if(!requestResponse) {
      result[i][0] = -1;
      result[i][1] = -1;
      continue;
    }

    // Measure data retreive time
    t1 = micros();
    int b = 0;
    while (Wire.available()) {
      buffer[b] = Wire.read();
      b++;
    }
    result[i][1] = micros() - t1;
  }
}

// Tests F1d, F2d, F3d (OPTIMIZED code)
void testSensorReadPerformanceOptimizedDetailed(long result[100][2], uint8_t device, uint8_t address, size_t bufferSize, uint8_t buffer[], size_t numIter = 100) {
  long t0, t1;
  bool requestResponse;
  for (int i = 0; i < numIter; i++) {
    // Measure data request time
    t0 = micros();
    Wire.beginTransmission(device);
    Wire.write(address);
    Wire.endTransmission(false);
    requestResponse = Wire.requestFrom(device, bufferSize) == bufferSize;
    result[i][0] = micros() - t0;

    if(!requestResponse) {
      result[i][0] = -1;
      result[i][1] = -1;
      continue;
    }

    // Measure data retreive time
    t1 = micros();
    for (int i = 0; i < bufferSize; i++) {
      buffer[i] = Wire.read();
    }
    result[i][1] = micros() - t1;
  }
}

// Test D, E, G
void testContinuousModePerformance(uint32_t result[101][4], uint8_t &iter) {
  switch (state) {
    case WAITING:
      if (micros() - stateTimestamp >= CONTINUOUS_SAMPLING_INTERVAL_MICROS) {
        state = READING;
      }
      break;

    case READING:
      // ============
      // // -- Test D (NO opti.); SINGLE TIMESTAMP
      // result[iter++][3] = micros() - stateTimestamp;
      // readAccelerometer_old(accXyz, ACC_2G_RANGE_SCALE_FACTOR_G);
      // readGyroscope_old(gyroXyz, GYRO_SCALE_FACTOR_LSB);
      // readMagnetometer_old(magXyz, MAG_SCALE_FACTOR_MG_LSB);
      // ============

      // ============
      // // -- Test E  (NO opti.); 3-TIMESTAMPs
      // result[iter][0] = micros();
      // readAccelerometer_old(accXyz, ACC_2G_RANGE_SCALE_FACTOR_G);
      // result[iter][1] = micros();
      // readGyroscope_old(gyroXyz, GYRO_SCALE_FACTOR_LSB);
      // result[iter][2] = micros();
      // readMagnetometer_old(magXyz, MAG_SCALE_FACTOR_MG_LSB);
      // result[iter++][3] = micros();
      // ============

      // ============
      // -- Test G  (optimized; raw values only); 3-TIMESTAMPs
      result[iter][0] = micros();
      readAccelerometerRaw(accRawData);
      result[iter][1] = micros();
      readGyroscopeRaw(gyroRawData);
      result[iter][2] = micros();
      readMagnetometerRaw(magRawData);
      result[iter++][3] = micros();
      // ============

      stateTimestamp = micros();
      state = WAITING;
      break;
  }
}

// Test H
float accXyzBackup[3];
float gyroXyzBackup[3];
float magXyzBackup[3];
void testContinuousModeRepeatReadings(uint32_t result[101][4], uint8_t &iter) {
  switch (state) {
    case WAITING:
      if (micros() - stateTimestamp >= CONTINUOUS_SAMPLING_INTERVAL_MICROS) {
        state = READING;
      }
      break;

    case READING:
      if (stateTimestamp > 0) {
        result[iter][0] = micros() - stateTimestamp;
      }

      readAccelerometer_old(accXyz, ACC_2G_RANGE_SCALE_FACTOR_G);
      readGyroscope_old(gyroXyz, GYRO_SCALE_FACTOR_LSB);
      readMagnetometer_old(magXyz, MAG_SCALE_FACTOR_MG_LSB);

      if (stateTimestamp > 0) {
        result[iter][1] = memcmp(accXyz, accXyzBackup, sizeof(accXyz)) == 0;
        result[iter][2] = memcmp(gyroXyz, gyroXyzBackup, sizeof(gyroXyz)) == 0;
        result[iter][3] = memcmp(magXyz, magXyzBackup, sizeof(magXyz)) == 0;
        iter++;
      }

      memcpy(accXyzBackup, accXyz, sizeof(accXyz));
      memcpy(gyroXyzBackup, gyroXyz, sizeof(gyroXyz));
      memcpy(magXyzBackup, magXyz, sizeof(magXyz));

      stateTimestamp = micros();
      state = WAITING;
      break;
  }
}



// ================================================
// === Loops
void setup() {
  // -- Serial
  Serial.begin(BAUD);

  // -- WiFi
  // WiFi.mode(WIFI_OFF);  // Only used in Tests A, B, C, D

  // -- I2C
  // setupSensorsBoard(I2CClockMode::STANDARD);  // Only used in Tests A, B, C
  setupSensorsBoard(I2CClockMode::FAST);

  // -- Startup delay
  delay(SYSTEM_STARTUP_DELAY_MS);

  // -- Run Test Suite
  // uint32_t result[100];
  // testAccelerometerReadPerformance(result);           // Test A - Count time taken reading data from Accelerometer (w/ and w/o WiFi, for both in I2C Standard and Fast Modes)
  // testGyroscopeReadPerformance(result);               // Test B - Count time taken reading data from Gyroscope (w/ and w/o WiFi, for both in I2C Standard and Fast Modes)
  // testMagnetometerReadPerformance(result);            // Test C - Count time taken reading data from Magnetometer (w/ and w/o WiFi, for both in I2C Standard and Fast Modes)
  // ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
  // testAccelerometerReadPerformanceOptimized(result);  // Test F1 - Optimized code; count time taken reading data from Accelerometer (w/ WiFi, in I2C Fast Mode)
  // testGyroscopeReadPerformanceOptimized(result);      // Test F2 - Optimized code; count time taken reading data from Gyroscope (w/ WiFi, in I2C Fast Mode)
  // testMagnetometerReadPerformanceOptimized(result);   // Test F3 - Optimized code; count time taken reading data from Magnetometer (w/ WiFi, in I2C Fast Mode)
  // ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
  long result[100][2];
  // -- Test F1d - Count read command time and receive data time from Accelerometer (w/ WiFi, in I2C Fast Mode)
  // testSensorReadPerformanceDetailed(result, ACC_ADDRESS, ACC_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawDataBuffer);             // old code
  // testSensorReadPerformanceOptimizedDetailed(result, ACC_ADDRESS, ACC_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawDataBuffer);    // OPTIMIZED code
  // -- Test F2d - Count read command time and receive data time from Gyroscope (w/ WiFi, in I2C Fast Mode)
  // testSensorReadPerformanceDetailed(result, GYRO_ADDRESS, GYRO_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawDataBuffer);           // old code
  // testSensorReadPerformanceOptimizedDetailed(result, GYRO_ADDRESS, GYRO_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawDataBuffer);  // OPTIMIZED code
  // -- Test F3d - Count read command time and receive data time from Magnetometer (w/ WiFi, in I2C Fast Mode)
  // testSensorReadPerformanceDetailed(result, MAG_ADDRESS, MAG_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawDataBuffer);             // old code
  testSensorReadPerformanceOptimizedDetailed(result, MAG_ADDRESS, MAG_DATA_ADDRESSES_START, I2C_DATA_BYTES, rawDataBuffer);    // OPTIMIZED code

  for (int i = 0; i < 100; i++) {
    // Serial.println(result[i]);  // Tests A, B, C, F1, F2, F3
    Serial.print(result[i][0]); Serial.print(" "); Serial.print(result[i][1]); Serial.print(" "); Serial.println(result[i][0]+result[i][1]);  // Tests F1d, F2d, F3d
  }
}

bool end = false;
bool printResults = false;
size_t numTests = 100;
uint8_t iter = 0;
// uint32_t result[101];
uint32_t result[100][4];
void loop() {
  // // Finish test condition
  // if (end) return;
  
  // // Print results
  // if (printResults) {
  //   printResults = false;
  //   for (int i = 0; i < numTests; i++) {
  //     // Serial.println(result[i]);  // Test D
  //     // Serial.print(result[i][1]-result[i][0]); Serial.print(" "); Serial.print(result[i][2]-result[i][1]); Serial.print(" "); Serial.println(result[i][3]-result[i][2]);  // Test E, G
      
  //     // FIXME properly implement Test H
  //     // Serial.print(result[i][0]); Serial.print(" "); Serial.print(result[i][1]); Serial.print(" "); Serial.print(result[i][2]); Serial.print(" "); Serial.println(result[i][3]);  // Test H
  //   }
  //   end = true;
  // }

  // // testContinuousModePerformance(result, iter);   // Test D - Test Continuous mode performance - count time between each read cycle (w/ and w/o WiFi); place regist before 3 sensor reads
  // // testContinuousModePerformance(result, iter);   // Test E - Test Continuous mode performance - count time between read each sensor (w/o optimizations) [test w/ WiFi only]
  // // testContinuousModePerformance(result, iter);   // Test G - Test Continuous mode performance - Optimized code; count time between read each sensor (w/o optimizations) [test w/ WiFi only]
  
  // // FIXME properly implement Test H
  // // testContinuousModeRepeatReadings(result, iter);           // Test H - Check unique data values read throught time  [w/ optimizations; w/ WiFi]
  // printResults = iter >= numTests;
}
