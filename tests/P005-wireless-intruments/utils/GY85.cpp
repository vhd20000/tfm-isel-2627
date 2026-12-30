#include <Arduino.h>
#include <Wire.h>
#include "GY85.h"



// ================================================
// === Constants (I2C addressess and registers)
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
const uint8_t GYRO_DLPF_FS_CONFIG = 0x1A;         // Gyroscope DLPF / FS configuration; the datasheet specifies a setting of FS_SEL=3; for a 1kHz of sample rate with a somewhat low pass filter (98Hz) the config is DLPF_CFG=2
const uint8_t GYRO_DATA_ADDRESSES_START = 0x1D;   // Gyroscope 1st Data Address - GYRO_XOUT_H; Data addresses go from 0x1D to 0x22 (each coord has 2 data addresses; on the registers the axis are ordered as XYZ)
const float GYRO_SCALE_FACTOR_LSB = 0.0696;       // Gyroscope Sensitivity Scale Factor; this value is defined on the datasheet, specifying a 14.375 LSB per °/s; the formula for the convertion is: rawValue / FACTOR <~> rawValue * (1/FACTOR); 1/FACTOR == 1/14.375 == ~0.0696

// Magnetometer (HMC5883L)
const uint8_t MAG_ADDRESS = 0x1E;                 // Magnetometer I2C address
const uint8_t MAG_CONFIG_A = 0x00;                // Magnetometer Configuration A (data output rate and measurement configurations) Register
const uint8_t MAG_CONFIG_A_CONFIG = 0x78;         // Magnetometer CONFIG_A setting; this is a 8bits config where bits 0-1 are for Measurement (MS=0), 2-4 for data output rate (DOR=6 <> 75Hz), 5-6 for num samples averaged (MA=3; for "8", that is the default) and 7 must be kept clear (01111000 <> 0x78)
const uint8_t MAG_REGISTER_MODE = 0x02;           // Magnetometer Register mode
const uint8_t MAG_CONTINUOUS_MODE = 0x00;         // Following the datasheet, to setup the magnetometer in continuous read mode the REGISTER_MODE register needs to be set at 00000000 <> 0x00 (the default is 0x01 -> Single read mode; after a read the magnetometer is set on Sleep mode) 
const uint8_t MAG_DATA_ADDRESSES_START = 0x03;    // Magnetometer 1st Data Address - Data Output X MSB Register; Data addresses go from 0x03 to 0x08 (each coord has 2 data addresses; on the registers the axis are ordered as XZY)
const float MAG_SCALE_FACTOR_MG_LSB = 0.92;       // Magnetometer Scale Factor; since the read values are kept on the default setting, the datasheet recommends apply a Gain value of 1090 to the output (ranges from -2048 to 2047); the resulting scale factor is calculated through this equation: 1000 mG / 1090 LSB = ~0.92 mG/LSB



// ================================================
// === GY85 functions implementation
void GY85::setupBoardSensors(uint8_t sdaPin, uint8_t sclPin, I2CClockMode clockFreq) {
  Wire.begin(sdaPin, sclPin);
  Wire.setClock(static_cast<uint32_t>(clockFreq));

  configAccelerometer();
  configGyroscope();
  configMagnetometer();

  _isBoardInitialized = _isAccelerometerInitialized && _isGyroscopeInitialized && _isMagnetometerInitialized;
}

// -- Accelerometer default config (800Hz ODR / continuous mode / 10bits data / 2g range values)
void GY85::configAccelerometer() {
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

  _isAccelerometerInitialized = true;
}

// -- Gyroscope default config (X-axis as Internal CLock referencce / 1kHz sample rate with 98Hz low-pass filter)
void GY85::configGyroscope() {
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

  _isGyroscopeInitialized = true;
}

// -- Magnetometer default config (75Hz ODR / continuous mode)
void GY85::configMagnetometer() {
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

  _isMagnetometerInitialized = true;
}

bool GY85::isBoardInitialized() {
    return _isBoardInitialized;
}


// -- Read sensors data (continuous mode)
bool GY85::getSensorRawData(uint8_t device, uint8_t address, size_t bufferSize, uint8_t buffer[]) {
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
bool GY85::readAccelerometerRaw(uint8_t rawData[]) {
  return getSensorRawData(ACC_ADDRESS, ACC_DATA_ADDRESSES_START, GY85::I2C_DATA_BYTES, rawData);
}

void GY85::processAccelerometerData(uint8_t rawData[], float data[], float scaleFactor) {
  // DEBUG METHOD - data processed to XYZ format, in g's
  data[0] = ((int16_t)(rawData[1] << 8) | rawData[0]) * scaleFactor;
  data[1] = ((int16_t)(rawData[3] << 8) | rawData[2]) * scaleFactor;
  data[2] = ((int16_t)(rawData[5] << 8) | rawData[4]) * scaleFactor;
}

void GY85::readAccelerometer(float xyz[]) {
  uint8_t rawDataBuffer[GY85::I2C_DATA_BYTES];
  if (!readAccelerometerRaw(rawDataBuffer)) {
    return;
  }
  processAccelerometerData(rawDataBuffer, xyz, ACC_2G_RANGE_SCALE_FACTOR_G);
}

// > Gyroscope
bool GY85::readGyroscopeRaw(uint8_t rawData[]) {
  return getSensorRawData(GYRO_ADDRESS, GYRO_DATA_ADDRESSES_START, GY85::I2C_DATA_BYTES, rawData);
}

void GY85::processGyroscopeData(uint8_t rawData[], float data[], float scaleFactor) {
  // DEBUG METHOD - data processed to XYZ format, in DEG/s
  data[0] = ((int16_t)(rawData[0] << 8) | rawData[1]) * scaleFactor;
  data[1] = ((int16_t)(rawData[2] << 8) | rawData[3]) * scaleFactor;
  data[2] = ((int16_t)(rawData[4] << 8) | rawData[5]) * scaleFactor;
}

void GY85::readGyroscope(float xyz[]) {
  uint8_t rawDataBuffer[GY85::I2C_DATA_BYTES];
  if(!readGyroscopeRaw(rawDataBuffer)) {
    return;
  }
  processGyroscopeData(rawDataBuffer, xyz, GYRO_SCALE_FACTOR_LSB);
}

// > Magnetometer
bool GY85::readMagnetometerRaw(uint8_t rawData[]) {
  return getSensorRawData(MAG_ADDRESS, MAG_DATA_ADDRESSES_START, GY85::I2C_DATA_BYTES, rawData);
}

void GY85::processMagnetometerData(uint8_t rawData[], float data[], float scaleFactor) {
  // DEBUG METHOD - data processed to XYZ format, in mG/LSb
  data[0] = ((int16_t)(rawData[0] << 8) | rawData[1]) * scaleFactor;
  data[1] = ((int16_t)(rawData[4] << 8) | rawData[5]) * scaleFactor;
  data[2] = ((int16_t)(rawData[2] << 8) | rawData[3]) * scaleFactor;
}

void GY85::readMagnetometer(float xyz[]) {
  uint8_t rawDataBuffer[GY85::I2C_DATA_BYTES];
  if(!readMagnetometerRaw(rawDataBuffer)) {
    return;
  }
  processMagnetometerData(rawDataBuffer, xyz, MAG_SCALE_FACTOR_MG_LSB);
}