#include "SystemManager.h"
#include "SettingsManager.h"
#include "LCDReporter.h"
#include "IRenogyController.h"
#include "RenogyMockController.h"
#include "SDLogger.h"
#include <Arduino.h>
#include <time.h>

SystemManager* SystemManager::GetInstance() {
    static SystemManager theInstance;
    return &theInstance;
}

SystemManager::SystemManager() : server(80) {}

void SystemManager::Begin() {
    LCDReporter::GetInstance()->ShowStatus("WiFi Config...");
    
    wm.setSTAStaticIPConfig(IPAddress(0,0,0,0), IPAddress(0,0,0,0), IPAddress(0,0,0,0));
    
    wm.setConfigPortalTimeout(180);
    if (!wm.autoConnect("SolarController-AP")) {
        Serial.println("Failed to connect and hit timeout");
        ESP.restart();
    }
    
    Serial.println("WiFi Connected");
    LCDReporter::GetInstance()->ShowStatus("WiFi Connected", WiFi.localIP().toString().c_str());
    
    SetDateTime();

    SetupWebServer();
    server.begin();
    
    ArduinoOTA.setHostname("SolarController");
    ArduinoOTA.begin();
}

void SystemManager::SetDateTime() {
    // AEST-10AEDT,M10.1.0,M4.1.0/3 (Melbourne timezone rules)
    configTzTime("AEST-10AEDT,M10.1.0,M4.1.0/3", "pool.ntp.org", "time.nist.gov");
    Serial.print("Waiting for NTP time sync: ");
    time_t now = time(nullptr);
    int retries = 0;
    while (now < 8 * 3600 * 2 && retries < 50) {
        delay(200);
        Serial.print(".");
        now = time(nullptr);
        retries++;
    }
    Serial.println();
    struct tm timeinfo;
    gmtime_r(&now, &timeinfo);
    Serial.printf("Time synced successfully.\n");
    SDLogger::GetInstance()->LogInfo("NTP time synchronized successfully.");
}

void SystemManager::Process() {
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
    html += "On-Grid Threshold (V): <input type=\"text\" name=\"onGrid\" value=\"" + String(settings->GetOnGridThreshold()) + "\"><br>";
    html += "On-Solar Threshold (V): <input type=\"text\" name=\"onSolar\" value=\"" + String(settings->GetOnSolarThreshold()) + "\"><br>";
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
    if (server.hasArg("onGrid")) settings->SetOnGridThreshold(server.arg("onGrid").toFloat());
    if (server.hasArg("onSolar")) settings->SetOnSolarThreshold(server.arg("onSolar").toFloat());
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
