#ifndef MQTTCONTROLLER_H
#define MQTTCONTROLLER_H

#include <stdint.h>
#include <PubSubClient.h>
#include <WiFiClientSecure.h>
#include "Config.h"

class MqttController
{
public:
    static MqttController *GetInstance();
    void Begin();
    
    void Process();
    bool PublishTelemetry(const String& payload);
    bool IsConnected();

private:
    static constexpr unsigned long InitialRetry = 15000;
    static constexpr unsigned long MaxRetry = 15 * 60000;
    MqttController();
    bool Connect();
    void HandleMQTTError(int errorCode);
    
    WiFiClientSecure wifiClient;
    PubSubClient mqtt;
    String brokerHost;
    bool wifiWasConnected = false;
    unsigned long lastRetryAttempt = 0;
    unsigned long retryDelay = 0;
};

#endif
