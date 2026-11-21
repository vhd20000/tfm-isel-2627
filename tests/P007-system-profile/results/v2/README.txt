

	Sensor's data read (w/o optimization)

Test A - Count time taken reading data from Accelerometer (w/ and w/o WiFi, for both in I2C Standard and Fast Modes)
Test B - Count time taken reading data from Gyroscope (w/ and w/o WiFi, for both in I2C Standard and Fast Modes)
Test C - Count time taken reading data from Magnetometer (w/ and w/o WiFi, for both in I2C Standard and Fast Modes)

=========

	Continuous data read mode (w/o optimization; I2C Fast Mode)

Test D - Test Continuous mode performance - count time between each read cycle (w/ and w/o WiFi); place regist before 3 sensor reads
Test E - Test Continuous mode performance - count time between read each sensor (test w/ WiFi only)

=========

	Code optimizations (I2C Fast Mode; w/ WiFi)

Test F - Repeat tests A/B/C, now w/ optimizations [Applied optimization: 1. change the 'while' to a 'for'; 2. use bufferSize which is a value defined on a const; 3. use Wire.endTransmission(false) to keep the same i2C bus after transmission]
Test G - Repeat test E, now w/ optimizations  [Applied optimization: 1. change the 'while' to a 'for'; 2. use bufferSize which is a value defined on a const; 3. use Wire.endTransmission(false) to keep the same i2C bus after transmission; 4. just read/use raw data]

=========

	Read data integrity [??; review this sention's name if makes sense] (w/ optimizations; I2C Fast Mode; w/ WiFi)

Test H - Check unique data values read thought time [N times]

