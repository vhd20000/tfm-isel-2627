#include <WiFi.h>



// ================================================
// === Enums
enum class ConnectionStatus : uint8_t {
  SUCCESS,
  WIFI_FAILED,
  UDP_FAILED
};



// ================================================
// === Communication class (WiFi / UDP / OSC) 
class WiFiOSC {
    public:
        ConnectionStatus setupConnection(const char ssid[], const char pass[], uint16_t port);
        bool connectToNetwork(const char ssid[], const char pass[]);
        bool beginUDP(uint16_t port);
        void sendOSCMessage(const char host[], uint16_t port, const char address[], uint8_t data[], const size_t dataSize);
    private:
        WiFiUDP _udp;
};
