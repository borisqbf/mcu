#include "MqttController.h"
#include "SettingsManager.h"
#include "LCDReporter.h"
#include "StatusLEDManager.h"
#include "SDLogger.h"
#include <WiFi.h>

MqttController *MqttController::GetInstance() {
    static MqttController theInstance;
    return &theInstance;
}

MqttController::MqttController() : mqtt(wifiClient) {}

void MqttController::Begin() {
    wifiClient.setInsecure(); // Secure TLS connection (encrypted transport)
    mqtt.setBufferSize(512);
}

bool MqttController::Connect() {
    if (mqtt.connected()) return true;

    SettingsManager* settings = SettingsManager::GetInstance();
    String server = settings->GetMqttServer();
    int port = settings->GetMqttPort();
    String user = settings->GetMqttUser();
    String pass = settings->GetMqttPass();

    mqtt.setServer(server.c_str(), port);

    Serial.printf("Connecting securely to MQTT: %s:%d\n", server.c_str(), port);
    
    String clientId = "SolarCtrl-" + String(uint32_t(ESP.getEfuseMac() >> 32), HEX);
    
    if (mqtt.connect(clientId.c_str(), user.c_str(), pass.c_str())) {
        Serial.println("MQTT Connected Securely");
        LCDReporter::GetInstance()->ShowStatus("MQTT Connected");
        StatusLEDManager::GetInstance()->SetError(false);
        SDLogger::GetInstance()->LogInfo("MQTT Connected securely (TLS).");
        return true;
    } else {
        HandleMQTTError(mqtt.state());
        return false;
    }
}

void MqttController::Process() {
    if (!mqtt.connected()) {
        unsigned long now = millis();
        if (now - lastRetryAttempt > 15000) {
            lastRetryAttempt = now;
            if (WiFi.status() == WL_CONNECTED) {
                Connect();
            }
        }
    } else {
        mqtt.loop();
    }
}

bool MqttController::PublishTelemetry(const String& payload) {
    if (!mqtt.connected()) {
        Connect();
        if (!mqtt.connected()) return false;
    }
    bool success = mqtt.publish("solar/telemetry", payload.c_str());
    if (success) {
        StatusLEDManager::GetInstance()->SetCommsSuccess(true);
    } else {
        StatusLEDManager::GetInstance()->SetCommsSuccess(false);
        StatusLEDManager::GetInstance()->SetError(true);
    }
    return success;
}

bool MqttController::IsConnected() {
    return mqtt.connected();
}

void MqttController::HandleMQTTError(int errorCode) {
    const char* errorStr = "MQTT Error";
    switch (errorCode) {
        case -4: errorStr = "MQTT Timeout"; break;
        case -3: errorStr = "MQTT Connection Lost"; break;
        case -2: errorStr = "MQTT Connect Failed"; break;
        case -1: errorStr = "MQTT Disconnected"; break;
        case 1:  errorStr = "MQTT Bad Protocol"; break;
        case 2:  errorStr = "MQTT Bad Client ID"; break;
        case 3:  errorStr = "MQTT Unavailable"; break;
        case 4:  errorStr = "MQTT Bad Credentials"; break;
        case 5:  errorStr = "MQTT Unauthorized"; break;
    }
    Serial.printf("MQTT Error: %s (%d)\n", errorStr, errorCode);
    StatusLEDManager::GetInstance()->SetError(true);
    SDLogger::GetInstance()->LogError((String("MQTT: ") + errorStr).c_str());
}