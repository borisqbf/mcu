#include "MqttController.h"
#include "MqttRootCA.h"
#include "SettingsManager.h"
#include "StatusLEDManager.h"
#include "SDLogger.h"
#include <WiFi.h>
#include <algorithm>

MqttController *MqttController::GetInstance() {
    static MqttController theInstance;
    return &theInstance;
}

MqttController::MqttController() : mqtt(wifiClient) {}

constexpr unsigned long MqttController::MaxRetry;

void MqttController::Begin() {
    wifiClient.setCACert(MQTT_ROOT_CA);
    mqtt.setBufferSize(512);
    mqtt.setSocketTimeout(5);
    wifiClient.setHandshakeTimeout(10);
}

bool MqttController::Connect() {
    if (mqtt.connected()) return true;

    SettingsManager* settings = SettingsManager::GetInstance();
    brokerHost = settings->GetMqttServer();
    int port = settings->GetMqttPort();
    String user = settings->GetMqttUser();
    String pass = settings->GetMqttPass();

    mqtt.setServer(brokerHost.c_str(), port);

    Serial.printf("Connecting securely to MQTT: %s:%d\n", brokerHost.c_str(), port);
    
    String clientId = "SolarCtrl-" + String(uint32_t(ESP.getEfuseMac() >> 32), HEX);
    
    if (mqtt.connect(clientId.c_str(), user.c_str(), pass.c_str())) {
        Serial.println("MQTT Connected Securely");
        StatusLEDManager::GetInstance()->SetMqttFault(false);
        SDLogger::GetInstance()->LogInfo("MQTT Connected securely (TLS).");
        return true;
    } else {
        HandleMQTTError(mqtt.state());
        return false;
    }
}

void MqttController::Process() {
    if (WiFi.status() != WL_CONNECTED) {
        if (wifiWasConnected) {
            wifiClient.stop();
            StatusLEDManager::GetInstance()->SetMqttFault(false);
        }
        wifiWasConnected = false;
        retryDelay = 0;
        return;
    }
    wifiWasConnected = true;

    if (mqtt.connected()) {
        if (!mqtt.loop()) StatusLEDManager::GetInstance()->SetMqttFault(true);
        return;
    }
    if (mqtt.state() == MQTT_CONNECTION_LOST) StatusLEDManager::GetInstance()->SetMqttFault(true);
    if (millis() - lastRetryAttempt >= retryDelay) {
        const bool connected = Connect();
        Serial.printf("[MQTT] Stack high-water mark: %u bytes free\n",
                      static_cast<unsigned int>(uxTaskGetStackHighWaterMark(nullptr)));
        lastRetryAttempt = millis();
        retryDelay = connected ? 0 : (retryDelay == 0 ? InitialRetry : std::min(retryDelay * 2, MaxRetry));
    }
}

bool MqttController::PublishTelemetry(const String& payload) {
    const bool success = mqtt.connected() && mqtt.publish("solar/telemetry", payload.c_str());
    StatusLEDManager::GetInstance()->SetMqttFault(!success);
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
    StatusLEDManager::GetInstance()->SetMqttFault(true);
    SDLogger::GetInstance()->LogError((String("MQTT: ") + errorStr).c_str());
}
