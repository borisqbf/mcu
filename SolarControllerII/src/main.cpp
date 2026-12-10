#include <Arduino.h>
#include "Config.h"
#include "SettingsManager.h"
#include "LCDReporter.h"
#include "StatusLEDManager.h"
#include "SDLogger.h"
#include "IRenogyController.h"
#include "RenogyController.h"
#include "RenogyMockController.h"
#include "MqttController.h"
#include "SystemManager.h"

// --- Global State ---
enum PowerMode : byte { OnSolar = 0, OnGrid = 1 };
PowerMode currentMode = OnGrid;
unsigned long lastTogglePressed = 0;

IRenogyController* activeRenogy = nullptr;

IRenogyController* GetActiveRenogyController() {
    return activeRenogy;
}

// --- Forward Declarations ---
void ToSolarMode();
void ToMainMode();
void ToggleMode();
void IRAM_ATTR IntCallback();

void TaskSystem(void *pvParameters);
void TaskControl(void *pvParameters);
void TaskTelemetry(void *pvParameters);

void setup() {
    Serial.begin(115200);
    
    pinMode(RELAY_PIN, OUTPUT);
    pinMode(SOLAR_MODE_LED_PIN, OUTPUT);
    pinMode(TOGGLE_PIN, INPUT_PULLUP);
    pinMode(MANUAL_PIN, INPUT_PULLDOWN);
    pinMode(DEBUG_PIN, INPUT_PULLUP);
    
    ToMainMode();
    
    SettingsManager::GetInstance()->Begin();
    LCDReporter::GetInstance()->Begin();
    StatusLEDManager::GetInstance()->Begin();
    SDLogger::GetInstance()->Begin();

    bool emulatorMode = (digitalRead(DEBUG_PIN) == HIGH);
    if (emulatorMode) {
        activeRenogy = RenogyMockController::GetInstance();
        SDLogger::GetInstance()->LogInfo("[BOOT] Starting in EMULATOR mode");
    } else {
        activeRenogy = RenogyController::GetInstance();
        SDLogger::GetInstance()->LogInfo("[BOOT] Starting in HARDWARE MODBUS mode");
    }

    activeRenogy->Begin();
    MqttController::GetInstance()->Begin();
    
    attachInterrupt(digitalPinToInterrupt(TOGGLE_PIN), IntCallback, RISING);

    xTaskCreatePinnedToCore(TaskSystem, "TaskSys", 8192, NULL, 1, NULL, 0);
    xTaskCreatePinnedToCore(TaskControl, "TaskCtrl", 4096, NULL, 2, NULL, 1);
    xTaskCreatePinnedToCore(TaskTelemetry, "TaskMqtt", 4096, NULL, 1, NULL, 1);
    
    SDLogger::GetInstance()->LogInfo("[BOOT] System Initialized.");
}

void loop() {
    vTaskDelay(pdMS_TO_TICKS(1000));
}

void ToSolarMode() {
    if (currentMode == OnGrid) {
        MqttController::GetInstance()->PublishTelemetry("{\"status\":\"Switching to Solar\"}");
        SDLogger::GetInstance()->LogInfo("Switching power mode to SOLAR");
    }
    currentMode = OnSolar;
    digitalWrite(SOLAR_MODE_LED_PIN, HIGH);
    digitalWrite(RELAY_PIN, HIGH);
    StatusLEDManager::GetInstance()->SetSolarMode(true);
}

void ToMainMode() {
    if (currentMode != OnGrid) {
        MqttController::GetInstance()->PublishTelemetry("{\"status\":\"Switching to Mains\"}");
        SDLogger::GetInstance()->LogInfo("Switching power mode to MAINS");
    }
    currentMode = OnGrid;
    digitalWrite(SOLAR_MODE_LED_PIN, LOW);
    digitalWrite(RELAY_PIN, LOW);
    StatusLEDManager::GetInstance()->SetSolarMode(false);
}

void ToggleMode() {
    if (currentMode == OnSolar) ToMainMode();
    else ToSolarMode();
}

void IRAM_ATTR IntCallback() {
    if (digitalRead(MANUAL_PIN) == HIGH) {
        unsigned long now = millis();
        if (now - lastTogglePressed > 400) {
            ToggleMode();
            lastTogglePressed = now;
        }
    }
}

void TaskSystem(void *pvParameters) {
    StatusLEDManager::GetInstance()->SetWiFiState(WIFI_LED_CONNECTING);
    SystemManager::GetInstance()->Begin();
    StatusLEDManager::GetInstance()->SetWiFiState(WIFI_LED_CONNECTED);
    SDLogger::GetInstance()->LogInfo("[TaskSystem] WiFi connected & Web/OTA active.");

    for (;;) {
        SystemManager::GetInstance()->Process();
        StatusLEDManager::GetInstance()->Update();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void TaskControl(void *pvParameters) {
    SettingsManager* settings = SettingsManager::GetInstance();
    LCDReporter* lcd = LCDReporter::GetInstance();
    
    for (;;) {
        if (activeRenogy->Poll()) {
            float vBat = activeRenogy->GetBatteryVoltage();
            float cChg = activeRenogy->GetBatteryChargingCurrent();
            
            lcd->ShowData(vBat, cChg);
            
            if (digitalRead(MANUAL_PIN) == LOW) {
                float onGridT = settings->GetOnGridThreshold();
                float onSolarT = settings->GetOnSolarThreshold();
                
                if (vBat < onGridT && vBat > 7.0) {
                    ToMainMode();
                } else if (vBat > onSolarT) {
                    ToSolarMode();
                }
            }
        } else {
            SDLogger::GetInstance()->LogError("[TaskControl] Renogy poll failed.");
        }
        vTaskDelay(pdMS_TO_TICKS(MODBUS_POLLING_PERIOD));
    }
}

void TaskTelemetry(void *pvParameters) {
    MqttController* mqtt = MqttController::GetInstance();
    unsigned long lastPublish = 0;
    
    for (;;) {
        if (WiFi.status() == WL_CONNECTED) {
            mqtt->Process();
            
            unsigned long now = millis();
            if (mqtt->IsConnected() && (now - lastPublish >= MQTT_SENDING_PERIOD || lastPublish == 0)) {
                RenogyData data = activeRenogy->GetData();
                if (mqtt->PublishTelemetry(data.toJSON())) {
                    lastPublish = now;
                    SDLogger::GetInstance()->LogInfo("[MQTT] Telemetry published.");
                } else {
                    SDLogger::GetInstance()->LogError("[MQTT] Failed to publish telemetry.");
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
