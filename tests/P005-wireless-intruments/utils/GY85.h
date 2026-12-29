// ================================================
// === Enums
enum class I2CClockMode : uint32_t {
  STANDARD = 100000,
  FAST = 400000
};



// ================================================
// === GY85 board class
class GY85 {
    public:
        static const size_t SENSOR_COUNT = 3;
        // -- Raw data buffer size (6 bytes, 2 bytes for each coord [X, Y, Z] -> 2x3 = 6)
        static const size_t I2C_DATA_BYTES = 6;
        // -- Sensors configuration
        void setupBoardSensors(uint8_t sdaPin, uint8_t sclPin, I2CClockMode clockFreq = I2CClockMode::STANDARD);
        void configAccelerometer();
        void configGyroscope();
        void configMagnetometer();
        bool isBoardInitialized();
        // -- Read sensors data (continuous mode)
        bool getSensorRawData(uint8_t device, uint8_t address, size_t bufferSize, uint8_t buffer[]);
        // > Accelerometer
        bool readAccelerometerRaw(uint8_t rawData[]);
        void processAccelerometerData(uint8_t rawData[], float data[], float scaleFactor);
        void readAccelerometer(float xyz[]);
        // > Gyroscope
        bool readGyroscopeRaw(uint8_t rawData[]);
        void processGyroscopeData(uint8_t rawData[], float data[], float scaleFactor);
        void readGyroscope(float xyz[]);
        // > Magnetometer
        bool readMagnetometerRaw(uint8_t rawData[]);
        void processMagnetometerData(uint8_t rawData[], float data[], float scaleFactor);
        void readMagnetometer(float xyz[]);
    private:
        bool _isBoardInitialized;
        bool _isAccelerometerInitialized;
        bool _isGyroscopeInitialized;
        bool _isMagnetometerInitialized;
};