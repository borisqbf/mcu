#include <Arduino.h>
#include <cmath>
#include <freertos/queue.h>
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

// TLS handshakes need more stack than the MQTT polling loop alone.
constexpr uint32_t MQTT_TASK_STACK_BYTES = 12 * 1024;

// --- Global State ---
enum PowerMode : byte { OnSolar = 0, OnGrid = 1 };
PowerMode currentMode = OnGrid;
TaskHandle_t controlTask = nullptr;
QueueHandle_t modeUpdates = nullptr;

IRenogyController* activeRenogy = nullptr;

IRenogyController* GetActiveRenogyController() {
    return activeRenogy;
}

// --- Forward Declarations ---
void SetPowerMode(PowerMode mode);
void IRAM_ATTR IntCallback();

void TaskSystem(void *pvParameters);
void TaskControl(void *pvParameters);
void TaskTelemetry(void *pvParameters);

void setup() {
    Serial.begin(115200);
    
    pinMode(RELAY_PIN, OUTPUT);
    pinMode(SOLAR_MODE_LED_PIN, OUTPUT);
    pinMode(TOGGLE_PIN, INPUT);
    pinMode(MANUAL_PIN, INPUT_PULLDOWN);
    pinMode(DEBUG_PIN, INPUT);
    
    digitalWrite(RELAY_PIN, LOW);
    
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
    
    modeUpdates = xQueueCreate(1, sizeof(PowerMode));
    if (xTaskCreatePinnedToCore(TaskControl, "TaskCtrl", 4096, NULL, 2, &controlTask, 1) == pdPASS) {
        attachInterrupt(digitalPinToInterrupt(TOGGLE_PIN), IntCallback, RISING);
    } else {
        SDLogger::GetInstance()->LogError("[BOOT] Unable to start relay control task.");
    }
    xTaskCreatePinnedToCore(TaskSystem, "TaskSys", 8192, NULL, 1, NULL, 0);
    if (xTaskCreatePinnedToCore(TaskTelemetry, "TaskMqtt", MQTT_TASK_STACK_BYTES, NULL, 1, NULL, 1) != pdPASS) {
        SDLogger::GetInstance()->LogError("[BOOT] Unable to start MQTT telemetry task.");
    }
    
    SDLogger::GetInstance()->LogInfo("[BOOT] System Initialized.");
}

void loop() {
    StatusLEDManager::GetInstance()->UpdateNetworkLED(WiFi.status() == WL_CONNECTED);
    vTaskDelay(pdMS_TO_TICKS(10));
}

void SetPowerMode(PowerMode mode) {
    if (mode == currentMode) return;

    const bool solar = mode == OnSolar;
    digitalWrite(RELAY_PIN, solar ? HIGH : LOW);
    currentMode = mode;
    StatusLEDManager::GetInstance()->SetSolarMode(solar);
    if (modeUpdates) xQueueOverwrite(modeUpdates, &mode);
    SDLogger::GetInstance()->LogInfo(solar ? "Switching power mode to SOLAR" : "Switching power mode to MAINS");
}

void IRAM_ATTR IntCallback() {
    BaseType_t taskWoken = pdFALSE;
    vTaskNotifyGiveFromISR(controlTask, &taskWoken);
    if (taskWoken == pdTRUE) portYIELD_FROM_ISR();
}

void TaskSystem(void *pvParameters) {
    SystemManager::GetInstance()->Begin();
    for (;;) {
        SystemManager::GetInstance()->Process();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void TaskControl(void *pvParameters) {
    SettingsManager* settings = SettingsManager::GetInstance();
    LCDReporter* lcd = LCDReporter::GetInstance();
    unsigned long lastPoll = millis() - MODBUS_POLLING_PERIOD;
    unsigned long lastToggle = millis() - 400;
    unsigned int failedPolls = 0;

    for (;;) {
        const unsigned long elapsed = millis() - lastPoll;
        const TickType_t wait = elapsed >= MODBUS_POLLING_PERIOD
            ? 0 : pdMS_TO_TICKS(MODBUS_POLLING_PERIOD - elapsed) + 1;
        if (ulTaskNotifyTake(pdTRUE, wait) && digitalRead(MANUAL_PIN) == HIGH) {
            const unsigned long now = millis();
            if (now - lastToggle >= 400) {
                lastToggle = now;
                SetPowerMode(currentMode == OnSolar ? OnGrid : OnSolar);
            }
        }
        if (millis() - lastPoll < MODBUS_POLLING_PERIOD) continue;

        lastPoll = millis();
        const bool pollSucceeded = activeRenogy->Poll();
        const RenogyData data = pollSucceeded ? activeRenogy->GetData() : RenogyData{};
        const float vBat = data.batteryVoltage;
        const bool automatic = digitalRead(MANUAL_PIN) == LOW;
        const bool validReading = pollSucceeded && std::isfinite(vBat) && vBat > 7.0f;
        StatusLEDManager::GetInstance()->SetRenogyHealthy(validReading);
        if (!validReading) {
            if (failedPolls < RENOGY_FAILURES_BEFORE_GRID) ++failedPolls;
            if (automatic && failedPolls >= RENOGY_FAILURES_BEFORE_GRID && currentMode == OnSolar) {
                SetPowerMode(OnGrid);
                SDLogger::GetInstance()->LogError("[TaskControl] Switched to mains after consecutive invalid Renogy readings.");
            }
            SDLogger::GetInstance()->LogError(pollSucceeded ? "[TaskControl] Invalid Renogy battery voltage."
                                                            : "[TaskControl] Renogy poll failed.");
            continue;
        }

        failedPolls = 0;
        if (automatic) {
            const VoltageThresholds thresholds = settings->GetVoltageThresholds();
            if (vBat < thresholds.onGrid) {
                SetPowerMode(OnGrid);
            } else if (vBat > thresholds.onSolar) {
                SetPowerMode(OnSolar);
            }
        }
        lcd->ShowData(vBat, data.batteryChargingCurrent);
    }
}

void TaskTelemetry(void *pvParameters) {
    MqttController* mqtt = MqttController::GetInstance();
    unsigned long lastPublish = 0;
    
    for (;;) {
        mqtt->Process();
        if (WiFi.status() == WL_CONNECTED) {
            PowerMode mode;
            if (mqtt->IsConnected() && modeUpdates && xQueueReceive(modeUpdates, &mode, 0) == pdTRUE) {
                mqtt->PublishTelemetry(mode == OnSolar ? "{\"status\":\"Switching to Solar\"}"
                                                       : "{\"status\":\"Switching to Mains\"}");
            }
            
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
