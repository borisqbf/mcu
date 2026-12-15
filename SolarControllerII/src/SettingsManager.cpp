#include "SettingsManager.h"
#include <cmath>

bool VoltageThresholds::IsValid() const {
    return std::isfinite(onGrid) && std::isfinite(onSolar) && onGrid < onSolar;
}

SettingsManager* SettingsManager::GetInstance() {
    static SettingsManager theInstance;
    return &theInstance;
}

void SettingsManager::Begin() {
    preferences.begin("solar-ctrl", false);
}

VoltageThresholds SettingsManager::GetVoltageThresholds() {
    VoltageThresholds thresholds;
    if (!preferences.isKey("voltageLimits") ||
        preferences.getBytes("voltageLimits", &thresholds, sizeof(thresholds)) != sizeof(thresholds)) {
        thresholds = {preferences.getFloat("onGridT", DEFAULT_ON_GRID_THRESHOLD),
                      preferences.getFloat("onSolarT", DEFAULT_ON_SOLAR_THRESHOLD)};
    }
    if (thresholds.IsValid()) return thresholds;
    return {DEFAULT_ON_GRID_THRESHOLD, DEFAULT_ON_SOLAR_THRESHOLD};
}

bool SettingsManager::SetVoltageThresholds(const VoltageThresholds& thresholds) {
    return thresholds.IsValid() &&
           preferences.putBytes("voltageLimits", &thresholds, sizeof(thresholds)) == sizeof(thresholds);
}

String SettingsManager::GetMqttServer() {
    return preferences.getString("mqttSrv", DEFAULT_MQTT_SERVER);
}

void SettingsManager::SetMqttServer(String value) {
    preferences.putString("mqttSrv", value);
}

int SettingsManager::GetMqttPort() {
    return preferences.getInt("mqttPort", DEFAULT_MQTT_PORT);
}

void SettingsManager::SetMqttPort(int value) {
    preferences.putInt("mqttPort", value);
}

String SettingsManager::GetMqttUser() {
    return preferences.getString("mqttUser", DEFAULT_MQTT_USER);
}

void SettingsManager::SetMqttUser(String value) {
    preferences.putString("mqttUser", value);
}

String SettingsManager::GetMqttPass() {
    return preferences.getString("mqttPass", DEFAULT_MQTT_PASS);
}

void SettingsManager::SetMqttPass(String value) {
    preferences.putString("mqttPass", value);
}
