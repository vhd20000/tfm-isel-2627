/*
 *  === GY-85 FIFO and INTERRUPT TEST ===
 */



#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
// -----------
#define PIN_AINT  0  // Accelerometer Interrupt pin
#define PIN_GINT  1  // Gyroscope Interrupt pin
#define PIN_MDRDY 3  // Magnetometer Interrupt pin
#define PIN_SDA   8  // I2C Serial Data Line pin
#define PIN_SCL   9  // I2C Serial Clock Line pin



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
// const uint8_t FIFO_STATUS_BYTE = 1;

// -- I2C addressess and registers
// Accelerometer (ADXL345)
const uint8_t ACC_ADDRESS = 0x53;                 // Accelerometer I2C address
const uint8_t ACC_POWER_CTL = 0x2D;               // Accelerometer Power Management Register (CTL = Control?)
const uint8_t ACC_POWER_CONFIG = 0x08;            // Accelerometer Power Configuration; to setup the accelerometer in Measure mode turn on 3rd bit in Power Management (0000 1000 -> 8 -> 0x08)
const uint8_t ACC_BW_RATE = 0x2C;                 // Accelerometer Data rate and power mode control
const uint8_t ACC_ODR_800_HZ = 0x0D;              // To change the data rate change the 0-3 bits on BW_RATE (800Hz rate code is 1101 -> 13 -> 0x0D)
const uint8_t ACC_DATA_FORMAT = 0x31;             // Accelerometer data format register
const uint8_t ACC_FIFO_CTL = 0x38;                // Accelerometer FIFO Control Register
const uint8_t ACC_FIFO_MODE_CONFIG = 0x90;        // Accelerometer FIFO Mode Configuration (FIFO_MODE / Trigger / Samples needed to trigger the watermak interrupt -> Stream=10b / Trigger=0b / Samples=16=10000b -> 10010000b <> 0x90)
const uint8_t ACC_INT_ENABLE = 0x2E;              // Accelerometer Interrupt enable control
const uint8_t ACC_INT_ENABLE_CONFIG = 0x02;       // Accelerometer Interrupt configuratiuon (Watermark interrupt bit on, everything else off <> 00000010b = 0x02)
const uint8_t ACC_DATA_CONFIG = 0x00;             // Used format for the Accelerometer data (FULL_RES = 0 -> use default 10-bit precision; Justify = 0 -> right-justified values; Range bits = 0 -> use a 2g range)
const uint8_t ACC_DATA_ADDRESSES_START = 0x32;    // Accelerometer 1st Data Address - DATAX0; Data addresses go from 0x32 to 0x37 (each coord has 2 data addresses; on the registers the axis are ordered as XYZ)
const float ACC_2G_RANGE_SCALE_FACTOR_G = 0.0039; // Accelerometer scale factor for 2g range (datasheet specifies a factor of 3.9mg = 0.0039g <> 4/1024 <> 4/2**10)



// ================================================
// === Variables
uint8_t rawDataBuffer[I2C_DATA_BYTES];
uint8_t accRawData[I2C_DATA_BYTES];
uint8_t gyroRawData[I2C_DATA_BYTES];
uint8_t magRawData[I2C_DATA_BYTES];
unsigned long stateTimestamp = 0;
// ---
volatile bool newRead = false;
uint8_t fifoDataCountBuffer[1];
uint8_t fifoDataCount = 0;
uint8_t fifoRawData[32][6];



// ================================================
// === Routines
void ARDUINO_ISR_ATTR accelerometerISR() {  // NOTE: used ARDUINO_ISR_ATTR (automatically decide where to place the code for quick access; uses the board default compile settings) here, but could've used IRAM_ATTR (it forces the code to be set on the board IRAM) instead 
  newRead = true;
}



// ================================================
// === I2C
// -- Sensors configuration
void setupSensorsBoard(I2CClockMode clockFreq = I2CClockMode::STANDARD) {
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(clockFreq);

  configAccelerometer();
  // configGyroscope();
  // configMagnetometer();
}

void configAccelerometer() {
  // Setup accelerometer interrupt pin
  pinMode(PIN_AINT, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_AINT), accelerometerISR, RISING);
  
  // Setup accelerometer interrupt (enable Watermark)
  Wire.beginTransmission(ACC_ADDRESS);
  Wire.write(ACC_INT_ENABLE);
  Wire.write(ACC_INT_ENABLE_CONFIG);
  Wire.endTransmission();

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

  // Setup accelerometer in FIFO Stream mode
  Wire.beginTransmission(ACC_ADDRESS);
  Wire.write(ACC_FIFO_CTL);
  Wire.write(ACC_FIFO_MODE_CONFIG);
  Wire.endTransmission();

  // Setup accelerometer in Measure Mode
  Wire.beginTransmission(ACC_ADDRESS);
  Wire.write(ACC_POWER_CTL);
  Wire.write(ACC_POWER_CONFIG);
  Wire.endTransmission(); // This returns a byte (0-5); 0 is success, others are errors
}

bool getSensorRawData(uint8_t device, uint8_t address, size_t bufferSize, uint8_t buffer[], bool repeatedStart=false) {
  // Access data address from device
  Wire.beginTransmission(device);
  Wire.write(address);
  Wire.endTransmission(repeatedStart);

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

void drainFIFO() {
  // Get current amount of data in FIFO
  getSensorRawData(ACC_ADDRESS, 0x39, 1, fifoDataCountBuffer);
  fifoDataCount = fifoDataCountBuffer[0] & 0x3F;
  
  // Read data from FIFO
  for (int i = 0; i < fifoDataCount; i++) {
    getSensorRawData(ACC_ADDRESS, ACC_DATA_ADDRESSES_START, I2C_DATA_BYTES, fifoRawData[i]);
  }
}



// ================================================
// === Loops
void setup() {
  // -- Serial
  Serial.begin(BAUD);

  // -- I2C
  setupSensorsBoard(I2CClockMode::FAST);

  // -- Startup
  delay(SYSTEM_STARTUP_DELAY_MS);
  drainFIFO();
  newRead = false;
}

unsigned long T0 = 0;
unsigned long T1 = 0;
bool printResults = false;
size_t numTests = 100;
uint8_t iter = 0;
uint32_t result[100];
void loop() {
  if (newRead && iter < numTests) {
    newRead = false;

    T0 = micros();
    drainFIFO();
    T1 = micros();
    result[iter++] = T1 - T0;

    // -- Print results
    // for (int i = 0; i < 32; i++) {
    //   for (int j = 0; j < 6; j++) {
    //     Serial.print(fifoRawData[i][j]); Serial.print(" ");
    //   }
    //   if (i < 31) {
    //     Serial.print(" / ");
    //   } else {
    //     Serial.println("");
    //   }
    // }
  }

  if (iter == numTests) {
    for (int i = 0; i < numTests; i++) {
      Serial.println(result[i]);
    }
    iter++;
  }
}
