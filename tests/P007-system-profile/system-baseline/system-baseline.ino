#include <WiFi.h>


// ========================================
// === Baseline (No Wi-Fi / No I2C)
void setupNormalMode() {
 WiFi.mode(WIFI_OFF);
}

void setupLowPowerMode() {
 WiFi.mode(WIFI_OFF);
 esp_sleep_enable_timer_wakeup(900 * 1000000); // 15 mins
 esp_light_sleep_start();
}

void setupDeepSleepMode() {
 WiFi.mode(WIFI_OFF);
 esp_sleep_enable_timer_wakeup(900 * 1000000); // 15 mins
 esp_deep_sleep_start();
}


// ========================================
// === System (Wi-Fi / I2C read)
// ...


// ========================================
// === Loops
void setup() {
//  setupNormalMode();
//  setupLowPowerMode();
 setupDeepSleepMode();
}

void loop() {}