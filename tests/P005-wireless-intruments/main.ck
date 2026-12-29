// ===   ESP32-C3 Wireless Instrument Test   ===
// 
// It controls a digital intrument through OSC messages
// sent over UDP
// 
// This script contains the main app execution cycle
// (controls the ChucK VM)


@import "osc-addresses.ck"
@import "pedal/Pedal.ck"
@import "slider/Slider.ck"


// =============================
// --- CONSTANTS

6449 => int OSC_PORT;


// =============================
// --- VARIABLES

OscIn oin;
OscMsg msg;
Pedal pedalInstrument;
Slider sliderInstrument(3450, 4095);


// =============================
// --- FUNCIONTS
fun void run() {
    setupOSC();

    while(true)
    {
        // Open OSC connection
        oin => now;

        // Handle OSC msgs
        while( oin.recv(msg) )
        {
            // Pedal
            if (msg.address == OscAddresses.PEDAL) {
                msg.getInt(0) => int value;
                pedalInstrument.play(value);
                // <<< "Address:", OscAddresses.PEDAL, "value:", value >>>;
            }
            // Slider
            else if (msg.address == OscAddresses.SLIDER) {
                msg.getInt(0) => int msb;
                msg.getInt(1) => int lsb;
                (msb << 8) + lsb => int value;
                sliderInstrument.play(value);
                intToBits(msb, 8) + " " + intToBits(lsb, 8) + "  (" + value + ")" => string receivedData;
                <<< "Address:", OscAddresses.SLIDER, " | ", "receivedData:", receivedData >>>;
            }
            // GY-85 test (movement sensor)
            else if (msg.address == OscAddresses.GY85) {
                msg.getInt(0) => int accX;
                msg.getInt(1) => int accY;
                msg.getInt(2) => int accZ;

                msg.getInt(3) => int gyrX;
                msg.getInt(4) => int gyrY;
                msg.getInt(5) => int gyrZ;

                msg.getInt(6) => int magX;
                msg.getInt(7) => int magY;
                msg.getInt(8) => int magZ;
                
                "" => string receivedData;
                receivedData + "ACC  X: " + accX + " Y: " + accY + " Z: " + accZ + " | " => receivedData;
                receivedData + "GYR  X: " + gyrX + " Y: " + gyrY + " Z: " + gyrZ + " | " => receivedData;
                receivedData + "MAG  X: " + magX + " Y: " + magY + " Z: " + magZ => receivedData;
                <<< "Address:", OscAddresses.GY85, " | ", receivedData >>>;
            }
            // Test GY-85 implementation (gy85-v2)
            else if (msg.address == OscAddresses.GY85_V2) {
                msg.getInt(0)  => int accX_LSB;
                msg.getInt(1)  => int accX_MSB;
                msg.getInt(2)  => int accY_LSB;
                msg.getInt(3)  => int accY_MSB;
                msg.getInt(4)  => int accZ_LSB;
                msg.getInt(5)  => int accZ_MSB;

                msg.getInt(6)  => int gyrX_MSB;
                msg.getInt(7)  => int gyrX_LSB;
                msg.getInt(8)  => int gyrY_MSB;
                msg.getInt(9)  => int gyrY_LSB;
                msg.getInt(10) => int gyrZ_MSB;
                msg.getInt(11) => int gyrZ_LSB;

                msg.getInt(12) => int magX_MSB;
                msg.getInt(13) => int magX_LSB;
                msg.getInt(14) => int magY_MSB;
                msg.getInt(15) => int magY_LSB;
                msg.getInt(16) => int magZ_MSB;
                msg.getInt(17) => int magZ_LSB;

                "" => string receivedData;
                receivedData + "ACC  X:" + accX_MSB + "/" + accX_LSB + "  Y:" + accY_MSB + "/" + accY_LSB + "  Z:" + accZ_MSB + "/" + accZ_LSB + " | " => receivedData;
                receivedData + "GYRO  X:" + gyrX_MSB + "/" + gyrX_LSB + "  Y:" + gyrY_MSB + "/" + gyrY_LSB + "  Z:" + gyrZ_MSB + "/" + gyrZ_LSB + " | " => receivedData;
                receivedData + "MAG  X:" + magX_MSB + "/" + magX_LSB + "  Y:" + magY_MSB + "/" + magY_LSB + "  Z:" + magZ_MSB + "/" + magZ_LSB => receivedData;
                <<< "Address:", OscAddresses.GY85_V2, " | ", receivedData >>>;
            }
            // else if () { ... }
        }
    }
}

fun void setupOSC() {
    OSC_PORT => oin.port;
    OscAddresses.getAllAddresses() @=> string addressess[];
    for (0 => int i; i < addressess.size(); i++) {
        oin.addAddress(addressess[i]);
    }
}

// DEBUG method
fun string intToBits(int val, int numBits) {
    "" => string bitStr;
    for (numBits - 1 => int i; i >= 0; i--) {
        if ((val >> i) & 1) {
            "1" +=> bitStr;
        } else {
            "0" +=> bitStr;
        }
    }
    return bitStr;
}


// =============================
// --- MAIN

run();
