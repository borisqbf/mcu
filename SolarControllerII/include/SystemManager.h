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
    SystemManager();
    void SetupWebServer();
    void HandleRoot();
    void HandleSave();
    void HandleDebug();
    void HandleDebugSave();
    void HandleLogs();
    void SetDateTime();
    
    WebServer server;
    WiFiManager wm;
};

#endif
