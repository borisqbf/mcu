#ifndef STATUSLEDMANAGER_H
#define STATUSLEDMANAGER_H

#include <Arduino.h>
#include <atomic>
#include "Config.h"

class StatusLEDManager {
public:
    static StatusLEDManager* GetInstance();

    void Begin();
    void SetRenogyHealthy(bool healthy);
    void SetMqttFault(bool hasFault);
    void SetSolarMode(bool isSolar);

    void UpdateNetworkLED(bool wifiConnected);

private:
    StatusLEDManager();
    
    std::atomic<bool> mqttFault{false};
};

#endif
