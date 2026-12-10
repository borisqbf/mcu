#ifndef STATUSLEDMANAGER_H
#define STATUSLEDMANAGER_H

#include <Arduino.h>
#include "Config.h"

enum WiFiLEDState {
    WIFI_LED_OFF,
    WIFI_LED_CONNECTING,
    WIFI_LED_CONNECTED
};

class StatusLEDManager {
public:
    static StatusLEDManager* GetInstance();

    void Begin();
    void SetError(bool isError);
    void SetCommsSuccess(bool isSuccess);
    void SetWiFiState(WiFiLEDState state);
    void SetSolarMode(bool isSolar);

    // Called frequently from a task (e.g., TaskSystem) for non-blocking blink
    void Update();

private:
    StatusLEDManager();
    
    bool errorState = false;
    bool commsSuccess = false;
    WiFiLEDState wifiState = WIFI_LED_OFF;
    bool solarMode = false;

    unsigned long lastBlinkTime = 0;
    bool blueLedToggle = false;
    const unsigned long BLINK_INTERVAL = 500; // ms
};

#endif
