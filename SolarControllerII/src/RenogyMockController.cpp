#include "RenogyMockController.h"
#include "StatusLEDManager.h"
#include "SDLogger.h"
#include <Arduino.h>

RenogyMockController* RenogyMockController::GetInstance() {
    static RenogyMockController instance;
    return &instance;
}

RenogyMockController::RenogyMockController() {
    xMutex = xSemaphoreCreateMutex();

    // Default mock info
    mockInfo.maxSupportedVltage = 24;
    mockInfo.chargingCurrentRating = 40;
    mockInfo.dischargingCurrentRating = 20;
    mockInfo.productType = 0;
    strncpy(mockInfo.productModel, "ROVER-MOCK-40A", sizeof(mockInfo.productModel));
    strncpy(mockInfo.softwareVersion, "V1.0.0", sizeof(mockInfo.softwareVersion));
    strncpy(mockInfo.hardwareVersion, "V1.0.0", sizeof(mockInfo.hardwareVersion));
    strncpy(mockInfo.serialNumber, "MOCK123456", sizeof(mockInfo.serialNumber));
    mockInfo.modbusAddress = 1;

    // Default mock data
    mockData.batteryVoltage = 24.8f;
    mockData.batteryChargingCurrent = 4.5f;
    mockData.panelVoltage = 36.2f;
    mockData.panelCurrent = 3.1f;
    mockData.panelPower = 112;
    mockData.batteryCapacitySoc = 88;
    mockData.batteryTemperature = 25;
    mockData.controllerTemperature = 32;
    mockData.chargingState = 3; // Boost/MPPT
    mockData.controllerFaults = 0;
}

void RenogyMockController::Begin() {
    SDLogger::GetInstance()->LogInfo("[EMULATOR] Renogy Mock Controller Initialized.");
    Serial.println("[EMULATOR] Mock Renogy device active.");
}

bool RenogyMockController::Poll() {
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        if (!manualOverride) {
            // Apply slight realistic fluctuations
            float vNoise = ((random(100) - 50) / 500.0f); // +/- 0.1V
            float aNoise = ((random(100) - 50) / 1000.0f); // +/- 0.05A
            mockData.batteryVoltage = constrain(mockData.batteryVoltage + vNoise, 20.0f, 29.0f);
            mockData.batteryChargingCurrent = constrain(mockData.batteryChargingCurrent + aNoise, 0.0f, 40.0f);
            mockData.panelPower = (uint16_t)(mockData.panelVoltage * mockData.panelCurrent);
        }
        xSemaphoreGive(xMutex);
    }
    StatusLEDManager::GetInstance()->SetCommsSuccess(true);
    return true;
}

float RenogyMockController::GetBatteryVoltage() {
    float v = 0;
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        v = mockData.batteryVoltage;
        xSemaphoreGive(xMutex);
    }
    return v;
}

float RenogyMockController::GetBatteryChargingCurrent() {
    float a = 0;
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        a = mockData.batteryChargingCurrent;
        xSemaphoreGive(xMutex);
    }
    return a;
}

RenogyData RenogyMockController::GetData() {
    RenogyData d;
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        d = mockData;
        xSemaphoreGive(xMutex);
    }
    return d;
}

RenogyInfo RenogyMockController::GetInfo() {
    RenogyInfo i;
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        i = mockInfo;
        xSemaphoreGive(xMutex);
    }
    return i;
}

void RenogyMockController::SetBatteryVoltage(float v) {
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        mockData.batteryVoltage = v;
        manualOverride = true;
        xSemaphoreGive(xMutex);
    }
    SDLogger::GetInstance()->LogInfo((String("[EMULATOR] Set BatteryVoltage = ") + String(v)).c_str());
}

void RenogyMockController::SetBatteryChargingCurrent(float a) {
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        mockData.batteryChargingCurrent = a;
        manualOverride = true;
        xSemaphoreGive(xMutex);
    }
}

void RenogyMockController::SetPanelVoltage(float v) {
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        mockData.panelVoltage = v;
        manualOverride = true;
        xSemaphoreGive(xMutex);
    }
}

void RenogyMockController::SetPanelPower(uint16_t w) {
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        mockData.panelPower = w;
        manualOverride = true;
        xSemaphoreGive(xMutex);
    }
}

void RenogyMockController::SetBatterySoc(uint8_t soc) {
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        mockData.batteryCapacitySoc = soc;
        manualOverride = true;
        xSemaphoreGive(xMutex);
    }
}

void RenogyMockController::SetFault(uint32_t fault) {
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        mockData.controllerFaults = fault;
        manualOverride = true;
        xSemaphoreGive(xMutex);
    }
}
