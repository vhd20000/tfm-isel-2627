#include <Arduino.h>
#include <WiFi.h>
#include <OSCMessage.h>
#include "WiFiOSC.h"



// ================================================
// === Constants (I2C addressess and registers)
// -- Wifi
const uint8_t WIFI_DISCONNECT_DELAY_MS = 100;
const uint16_t MAX_NETWORK_CONNECTION_TRIES = 120;  // 120 tries * 500ms = 60000ms = 60s = 1min trying
const uint16_t TIME_BETWEEN_CONNECT_TRIES_MS = 500;



// ================================================
// === Connection functions implementation
ConnectionStatus WiFiOSC::setupConnection(const char ssid[], const char pass[], uint16_t port) {
    if (!connectToNetwork(ssid, pass)) {
        return ConnectionStatus::WIFI_FAILED;
    }
    
    if (!beginUDP(port)) {
        return ConnectionStatus::UDP_FAILED;
    }

    return ConnectionStatus::SUCCESS;
}

// -- Wi-Fi
bool WiFiOSC::connectToNetwork(const char ssid[], const char pass[]) {
  // Set WiFi to station mode and disconnect from an AP if it was previously connected
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(WIFI_DISCONNECT_DELAY_MS);

  // Connect to Wi-Fi network
  Serial.print("Connecting to "); Serial.print(ssid); Serial.print(" ");
  WiFi.begin(ssid, pass);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);

  // Wait until connection is established, stop if MAX_NETWORK_CONNECTION_TRIES is exceeded
  int retryCount = 0;
  while (WiFi.status() != WL_CONNECTED) {
    if (retryCount > MAX_NETWORK_CONNECTION_TRIES) {
      Serial.print("Unable to connect to "); Serial.print(ssid); Serial.println(", please try again");
      return false;
    }

    delay(TIME_BETWEEN_CONNECT_TRIES_MS);
    Serial.print(".");
    retryCount++;
  }

  // Connection successful
  Serial.print("\nDevice successfully connected to "); Serial.print(ssid); Serial.print(" (IP: "); Serial.print( WiFi.localIP() ); Serial.println(")");
  return true;
}

// -- UDP
bool WiFiOSC::beginUDP(uint16_t port) {
  return _udp.begin(port);
}

// -- OSC
void WiFiOSC::sendOSCMessage(const char host[], uint16_t port, const char address[], uint8_t data[], const size_t dataSize) {
  // Build OSC message
  OSCMessage msg(address);
  for (int i = 0; i < dataSize; i++) {
    msg.add(data[i]);
  }
  
  // Send one UDP datagram to ChucK
  if (_udp.beginPacket(host, port)) {
    msg.send(_udp);
    _udp.endPacket();
  }

  // Release msg allocated memory
  msg.empty();
}