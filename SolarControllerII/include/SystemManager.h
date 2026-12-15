#ifndef SYSTEMMANAGER_H
#define SYSTEMMANAGER_H

#include <WiFiManager.h>
#include <WebServer.h>
#include <ArduinoOTA.h>

class SystemManager {
public:
    static SystemManager* GetInstance();
    void Begin();
    void Process();

private:
    static constexpr unsigned long InitialWiFiRetry = 60000;
    static constexpr unsigned long MaxWiFiRetry = 30 * 60000;
    SystemManager();
    void SetupWebServer();
    void HandleRoot();
    void HandleSave();
    void HandleDebug();
    void HandleDebugSave();
    void HandleLogs();
    void StartNetworkServices();
    
    WebServer server;
    WiFiManager wm;
    bool networkServicesStarted = false;
    bool wifiWasConnected = false;
    bool wifiAttempted = false;
    unsigned long lastWiFiAttempt = 0;
    unsigned long wifiRetryDelay = 0;
};

#endif
