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

void StatusLEDManager::SetError(bool isError) {
    errorState = isError;
    digitalWrite(RED_LED_PIN, errorState ? HIGH : LOW);
}

void StatusLEDManager::SetCommsSuccess(bool isSuccess) {
    commsSuccess = isSuccess;
    digitalWrite(GREEN_LED_PIN, commsSuccess ? HIGH : LOW);
    if (isSuccess) {
        // If comms succeeded, clear active error state
        SetError(false);
    }
}

void StatusLEDManager::SetWiFiState(WiFiLEDState state) {
    wifiState = state;
    if (wifiState == WIFI_LED_OFF) {
        digitalWrite(BLUE_LED_PIN, LOW);
    } else if (wifiState == WIFI_LED_CONNECTED) {
        digitalWrite(BLUE_LED_PIN, HIGH);
    }
}

void StatusLEDManager::SetSolarMode(bool isSolar) {
    solarMode = isSolar;
    digitalWrite(SOLAR_MODE_LED_PIN, solarMode ? HIGH : LOW);
}

void StatusLEDManager::Update() {
    if (wifiState == WIFI_LED_CONNECTING) {
        unsigned long now = millis();
        if (now - lastBlinkTime >= BLINK_INTERVAL) {
            lastBlinkTime = now;
            blueLedToggle = !blueLedToggle;
            digitalWrite(BLUE_LED_PIN, blueLedToggle ? HIGH : LOW);
        }
    }
}
