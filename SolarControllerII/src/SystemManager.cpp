#include "SystemManager.h"
#include "SettingsManager.h"
#include "IRenogyController.h"
#include "RenogyMockController.h"
#include "SDLogger.h"
#include <Arduino.h>
#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <time.h>

static bool ParseThreshold(String input, float& value) {
    input.trim();
    const char* start = input.c_str();
    char* end = nullptr;
    errno = 0;
    value = std::strtof(start, &end);
    return end != start && *end == '\0' && errno == 0;
}

SystemManager* SystemManager::GetInstance() {
    static SystemManager theInstance;
    return &theInstance;
}

SystemManager::SystemManager() : server(80) {}

constexpr unsigned long SystemManager::MaxWiFiRetry;

void SystemManager::Begin() {
    wm.setSTAStaticIPConfig(IPAddress(0,0,0,0), IPAddress(0,0,0,0), IPAddress(0,0,0,0));
    wm.setConnectTimeout(15);
    wm.setConfigPortalTimeout(180);
    wm.setWiFiAutoReconnect(false);
}

void SystemManager::StartNetworkServices() {
    configTzTime("AEST-10AEDT,M10.1.0,M4.1.0/3", "pool.ntp.org", "time.nist.gov");
    SetupWebServer();
    server.begin();
    ArduinoOTA.setHostname("SolarController");
    ArduinoOTA.begin();
    networkServicesStarted = true;
    SDLogger::GetInstance()->LogInfo("[TaskSystem] WiFi connected & Web/OTA active.");
}

void SystemManager::Process() {
    if (WiFi.status() != WL_CONNECTED) {
        if (wifiWasConnected) {
            wifiWasConnected = false;
            wifiRetryDelay = 0;
        }
        if (millis() - lastWiFiAttempt >= wifiRetryDelay) {
            if (!wifiAttempted || !wm.getWiFiIsSaved()) {
                wm.autoConnect("SolarController-AP");
            } else {
                WiFi.begin();
            }
            if (wifiRetryDelay == 0 && WiFi.status() != WL_CONNECTED) {
                SDLogger::GetInstance()->LogInfo("[TaskSystem] WiFi unavailable; continuing offline.");
            }
            wifiAttempted = true;
            lastWiFiAttempt = millis();
            wifiRetryDelay = wifiRetryDelay == 0 ? InitialWiFiRetry
                : std::min(wifiRetryDelay * 2, MaxWiFiRetry);
        }
        if (WiFi.status() != WL_CONNECTED) return;
    }
    wifiWasConnected = true;
    if (!networkServicesStarted) StartNetworkServices();
    server.handleClient();
    ArduinoOTA.handle();
}

void SystemManager::SetupWebServer() {
    server.on("/", [this]() { HandleRoot(); });
    server.on("/save", [this]() { HandleSave(); });
    server.on("/debug", [this]() { HandleDebug(); });
    server.on("/debug/save", [this]() { HandleDebugSave(); });
    server.on("/logs", [this]() { HandleLogs(); });
}

void SystemManager::HandleRoot() {
    SettingsManager* settings = SettingsManager::GetInstance();
    
    extern IRenogyController* GetActiveRenogyController();
    IRenogyController* renogy = GetActiveRenogyController();
    RenogyData data = renogy->GetData();
    
    String html = "<html><body><h1>Solar Controller II</h1>";
    if (renogy->IsEmulator()) {
        html += "<p style=\"color:orange;\"><b>[EMULATOR MODE ACTIVE]</b> <a href=\"/debug\">Control Emulator</a></p>";
    }
    html += "<p><a href=\"/logs\">View SD Card Logs</a></p>";
    html += "<p>Battery Voltage: " + String(data.batteryVoltage) + "V</p>";
    html += "<p>Charging Current: " + String(data.batteryChargingCurrent) + "A</p>";
    html += "<hr><h2>Settings</h2>";
    html += "<form action=\"/save\" method=\"POST\">";
    const VoltageThresholds thresholds = settings->GetVoltageThresholds();
    char onGrid[24], onSolar[24];
    snprintf(onGrid, sizeof(onGrid), "%.9g", thresholds.onGrid);
    snprintf(onSolar, sizeof(onSolar), "%.9g", thresholds.onSolar);
    html += String("On-Grid Threshold (V): <input type=\"number\" step=\"any\" required name=\"onGrid\" value=\"") + onGrid + "\"><br>";
    html += String("On-Solar Threshold (V): <input type=\"number\" step=\"any\" required name=\"onSolar\" value=\"") + onSolar + "\"><br>";
    html += "MQTT Server: <input type=\"text\" name=\"mqttSrv\" value=\"" + settings->GetMqttServer() + "\"><br>";
    html += "MQTT Port: <input type=\"text\" name=\"mqttPort\" value=\"" + String(settings->GetMqttPort()) + "\"><br>";
    html += "MQTT User: <input type=\"text\" name=\"mqttUser\" value=\"" + settings->GetMqttUser() + "\"><br>";
    html += "MQTT Pass: <input type=\"password\" name=\"mqttPass\" value=\"" + settings->GetMqttPass() + "\"><br>";
    html += "<input type=\"submit\" value=\"Save\">";
    html += "</form></body></html>";
    
    server.send(200, "text/html", html);
}

void SystemManager::HandleSave() {
    SettingsManager* settings = SettingsManager::GetInstance();
    const bool hasGrid = server.hasArg("onGrid");
    const bool hasSolar = server.hasArg("onSolar");
    if (hasGrid || hasSolar) {
        VoltageThresholds thresholds = settings->GetVoltageThresholds();
        if ((hasGrid && !ParseThreshold(server.arg("onGrid"), thresholds.onGrid)) ||
            (hasSolar && !ParseThreshold(server.arg("onSolar"), thresholds.onSolar)) ||
            !thresholds.IsValid()) {
            server.send(400, "text/html", "Enter two valid voltages. The on-grid threshold must be lower than the on-solar threshold. <a href=\"/\">Back</a>");
            return;
        }
        if (!settings->SetVoltageThresholds(thresholds)) {
            server.send(500, "text/html", "Unable to save voltage thresholds. <a href=\"/\">Back</a>");
            return;
        }
    }
    if (server.hasArg("mqttSrv")) settings->SetMqttServer(server.arg("mqttSrv"));
    if (server.hasArg("mqttPort")) settings->SetMqttPort(server.arg("mqttPort").toInt());
    if (server.hasArg("mqttUser")) settings->SetMqttUser(server.arg("mqttUser"));
    if (server.hasArg("mqttPass")) settings->SetMqttPass(server.arg("mqttPass"));
    
    server.send(200, "text/html", "Settings Saved. <a href=\"/\">Back</a>");
}

void SystemManager::HandleDebug() {
    extern IRenogyController* GetActiveRenogyController();
    IRenogyController* renogy = GetActiveRenogyController();

    if (!renogy->IsEmulator()) {
        server.send(200, "text/html", "<h3>Emulator is NOT active. Pull DEBUG_PIN HIGH and reboot to enable.</h3><a href=\"/\">Back</a>");
        return;
    }

    RenogyMockController* mock = (RenogyMockController*)renogy;
    RenogyData data = mock->GetData();
    RenogyInfo info = mock->GetInfo();

    String html = "<html><body><h1>Renogy Emulator Debug UI</h1>";
    html += "<p><a href=\"/\">&larr; Back to Main</a></p>";
    html += "<form action=\"/debug/save\" method=\"POST\">";
    html += "Battery Voltage (V): <input type=\"text\" name=\"batV\" value=\"" + String(data.batteryVoltage) + "\"><br>";
    html += "Charging Current (A): <input type=\"text\" name=\"batA\" value=\"" + String(data.batteryChargingCurrent) + "\"><br>";
    html += "Panel Voltage (V): <input type=\"text\" name=\"panelV\" value=\"" + String(data.panelVoltage) + "\"><br>";
    html += "Panel Power (W): <input type=\"text\" name=\"panelP\" value=\"" + String(data.panelPower) + "\"><br>";
    html += "Battery SOC (%): <input type=\"text\" name=\"soc\" value=\"" + String(data.batteryCapacitySoc) + "\"><br>";
    html += "Controller Faults: <input type=\"text\" name=\"faults\" value=\"" + String(data.controllerFaults) + "\"><br>";
    html += "<input type=\"submit\" value=\"Apply Mock Values\">";
    html += "</form>";
    html += "<hr><h3>Controller Info</h3>";
    html += "<p>Model: " + String(info.productModel) + "</p>";
    html += "<p>Serial: " + String(info.serialNumber) + "</p>";
    html += "</body></html>";

    server.send(200, "text/html", html);
}

void SystemManager::HandleDebugSave() {
    extern IRenogyController* GetActiveRenogyController();
    IRenogyController* renogy = GetActiveRenogyController();

    if (renogy->IsEmulator()) {
        RenogyMockController* mock = (RenogyMockController*)renogy;
        if (server.hasArg("batV")) mock->SetBatteryVoltage(server.arg("batV").toFloat());
        if (server.hasArg("batA")) mock->SetBatteryChargingCurrent(server.arg("batA").toFloat());
        if (server.hasArg("panelV")) mock->SetPanelVoltage(server.arg("panelV").toFloat());
        if (server.hasArg("panelP")) mock->SetPanelPower(server.arg("panelP").toInt());
        if (server.hasArg("soc")) mock->SetBatterySoc(server.arg("soc").toInt());
        if (server.hasArg("faults")) mock->SetFault(server.arg("faults").toInt());
    }

    server.send(200, "text/html", "Mock Values Applied. <a href=\"/debug\">Back to Debug UI</a>");
}

void SystemManager::HandleLogs() {
    String logs = SDLogger::GetInstance()->GetRecentLogs(50);
    String html = "<html><body><h1>SD Card Logs</h1>";
    html += "<p><a href=\"/\">&larr; Back to Main</a></p>";
    html += "<pre style=\"background:#f4f4f4;padding:10px;\">" + logs + "</pre>";
    html += "</body></html>";
    server.send(200, "text/html", html);
}
