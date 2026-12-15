#include "StatusLEDManager.h"

StatusLEDManager* StatusLEDManager::GetInstance() {
    static StatusLEDManager instance;
    return &instance;
}

StatusLEDManager::StatusLEDManager() {}

void StatusLEDManager::Begin() {
    pinMode(RED_LED_PIN, OUTPUT);
    pinMode(GREEN_LED_PIN, OUTPUT);
    pinMode(BLUE_LED_PIN, OUTPUT);
    pinMode(SOLAR_MODE_LED_PIN, OUTPUT);

    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(GREEN_LED_PIN, LOW);
    digitalWrite(BLUE_LED_PIN, LOW);
    digitalWrite(SOLAR_MODE_LED_PIN, LOW);
}

void StatusLEDManager::SetRenogyHealthy(bool healthy) {
    digitalWrite(RED_LED_PIN, healthy ? LOW : HIGH);
    digitalWrite(GREEN_LED_PIN, healthy ? HIGH : LOW);
}

void StatusLEDManager::SetMqttFault(bool hasFault) {
    mqttFault.store(hasFault, std::memory_order_relaxed);
}

void StatusLEDManager::SetSolarMode(bool isSolar) {
    digitalWrite(SOLAR_MODE_LED_PIN, isSolar ? HIGH : LOW);
}

void StatusLEDManager::UpdateNetworkLED(bool wifiConnected) {
    const unsigned long halfPeriodMs = wifiConnected ? 125 : 500;
    const bool blink = !wifiConnected || mqttFault.load(std::memory_order_relaxed);
    const bool on = !blink || (millis() / halfPeriodMs) % 2 == 0;
    digitalWrite(BLUE_LED_PIN, on ? HIGH : LOW);
}
