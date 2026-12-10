#ifndef SETTINGSMANAGER_H
#define SETTINGSMANAGER_H

#include <Preferences.h>
#include "Config.h"

class SettingsManager {
public:
    static SettingsManager* GetInstance();
    
    void Begin();
    
    float GetOnGridThreshold();
    void SetOnGridThreshold(float value);
    
    float GetOnSolarThreshold();
    void SetOnSolarThreshold(float value);
    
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
