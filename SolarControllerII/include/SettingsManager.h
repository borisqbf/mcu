#ifndef SETTINGSMANAGER_H
#define SETTINGSMANAGER_H

#include <Preferences.h>
#include "Config.h"

struct VoltageThresholds {
    float onGrid;
    float onSolar;

    bool IsValid() const;
};

class SettingsManager {
public:
    static SettingsManager* GetInstance();
    
    void Begin();
    
    VoltageThresholds GetVoltageThresholds();
    bool SetVoltageThresholds(const VoltageThresholds& thresholds);
    
    String GetMqttServer();
    void SetMqttServer(String value);
    
    int GetMqttPort();
    void SetMqttPort(int value);
    
    String GetMqttUser();
    void SetMqttUser(String value);
    
    String GetMqttPass();
    void SetMqttPass(String value);

private:
    SettingsManager() {}
    Preferences preferences;
};

#endif
