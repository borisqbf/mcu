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
    
    bool Connect();
    void Process();
    bool PublishTelemetry(const String& payload);
    bool IsConnected();

private:
    MqttController();
    void HandleMQTTError(int errorCode);
    
    WiFiClientSecure wifiClient;
    PubSubClient mqtt;
    unsigned long lastRetryAttempt = 0;
};

#endif
