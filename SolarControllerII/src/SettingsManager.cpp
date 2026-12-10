#include "SettingsManager.h"

SettingsManager* SettingsManager::GetInstance() {
    static SettingsManager theInstance;
    return &theInstance;
}

void SettingsManager::Begin() {
    preferences.begin("solar-ctrl", false);
}

float SettingsManager::GetOnGridThreshold() {
    return preferences.getFloat("onGridT", DEFAULT_ON_GRID_THRESHOLD);
}

void SettingsManager::SetOnGridThreshold(float value) {
    preferences.putFloat("onGridT", value);
}

float SettingsManager::GetOnSolarThreshold() {
    return preferences.getFloat("onSolarT", DEFAULT_ON_SOLAR_THRESHOLD);
}

void SettingsManager::SetOnSolarThreshold(float value) {
    preferences.putFloat("onSolarT", value);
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
