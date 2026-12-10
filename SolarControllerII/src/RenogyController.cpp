#include "RenogyController.h"
#include "LCDReporter.h"
#include "StatusLEDManager.h"
#include "SDLogger.h"
#include <Arduino.h>

RenogyController *RenogyController::GetInstance()
{
    static RenogyController theInstance;
    return &theInstance;
}

RenogyController::RenogyController()
{
    xMutex = xSemaphoreCreateMutex();
}

void RenogyController::Begin()
{
    Serial2.begin(9600, SERIAL_8N1, RX2_PIN, TX2_PIN);
    node.begin(modbusAddress, Serial2);
}

float RenogyController::GetBatteryVoltage() {
    float val = 0;
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        val = renogyData.batteryVoltage;
        xSemaphoreGive(xMutex);
    }
    return val;
}

float RenogyController::GetBatteryChargingCurrent() {
    float val = 0;
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        val = renogyData.batteryChargingCurrent;
        xSemaphoreGive(xMutex);
    }
    return val;
}

RenogyData RenogyController::GetData() {
    RenogyData copy;
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
        copy = renogyData;
        xSemaphoreGive(xMutex);
    }
    return copy;
}

RenogyInfo RenogyController::GetInfo() {
    RenogyInfo copy;
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
        copy = renogyInfo;
        xSemaphoreGive(xMutex);
    }
    return copy;
}


bool RenogyController::Poll() {
    bool infoOk = ReadInfoRegisters();
    vTaskDelay(pdMS_TO_TICKS(100)); // Short gap between reads
    bool dataOk = ReadDataRegisters();
    bool success = infoOk && dataOk;
    if (success) {
        StatusLEDManager::GetInstance()->SetCommsSuccess(true);
    } else {
        StatusLEDManager::GetInstance()->SetCommsSuccess(false);
        StatusLEDManager::GetInstance()->SetError(true);
    }
    return success;
}

void RenogyController::HandleModbusError(uint8_t errorCode)
{
    const char *errorStr = "Unknown Modbus Err";
    switch (errorCode)
    {
    case node.ku8MBIllegalDataAddress: errorStr = "Illegal Address"; break;
    case node.ku8MBIllegalDataValue:   errorStr = "Illegal Value"; break;
    case node.ku8MBIllegalFunction:    errorStr = "Illegal Func"; break;
    case node.ku8MBSlaveDeviceFailure: errorStr = "Slave Failure"; break;
    case node.ku8MBInvalidSlaveID:     errorStr = "Invalid ID"; break;
    case node.ku8MBInvalidFunction:    errorStr = "Invalid Func"; break;
    case node.ku8MBResponseTimedOut:   errorStr = "Modbus Timeout"; break;
    case node.ku8MBInvalidCRC:         errorStr = "CRC Error"; break;
    }
    Serial.printf("Modbus Error: %s (0x%02X)\n", errorStr, errorCode);
    LCDReporter::GetInstance()->ShowError(errorStr);
    StatusLEDManager::GetInstance()->SetError(true);
    SDLogger::GetInstance()->LogError((String("Modbus: ") + errorStr).c_str());
}


uint32_t RenogyController::Combined(uint16_t low, uint16_t high)
{
    return (static_cast<uint32_t>(high) << 16) | ((static_cast<uint32_t>(low)) & 0xFFFF);
}

bool RenogyController::ReadDataRegisters()
{
    uint8_t result = node.readHoldingRegisters(0x100, numDataRegisters);

    if (result != node.ku8MBSuccess)
    {
        HandleModbusError(result);
        return false;
    }

    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
        renogyData.batteryCapacitySoc = node.getResponseBuffer(0);
        renogyData.batteryVoltage = node.getResponseBuffer(1) * 0.1f;
        renogyData.batteryChargingCurrent = node.getResponseBuffer(2) * 0.01f;

        uint16_t rawTemp = node.getResponseBuffer(3); 
        renogyData.controllerTemperature = rawTemp >> 8;
        renogyData.batteryTemperature = rawTemp & 0xFF;

        renogyData.loadVoltage = node.getResponseBuffer(4) * 0.1f;
        renogyData.loadCurrent = node.getResponseBuffer(5) * 0.01f;
        renogyData.loadPower = node.getResponseBuffer(6);
        renogyData.panelVoltage = node.getResponseBuffer(7) * 0.1f;
        renogyData.panelCurrent = node.getResponseBuffer(8) * 0.01f;
        renogyData.panelPower = node.getResponseBuffer(9);

        renogyData.minBatteryVoltageToday = node.getResponseBuffer(11) * 0.1f;
        renogyData.maxBatteryVoltageToday = node.getResponseBuffer(12) * 0.1f;
        renogyData.maxChargingCurrentToday = node.getResponseBuffer(13) * 0.01f;
        renogyData.maxDischargingCurrentToday = node.getResponseBuffer(14) * 0.01f;
        renogyData.maxChargePowerToday = node.getResponseBuffer(15);
        renogyData.maxDischargePowerToday = node.getResponseBuffer(16);
        renogyData.chargeAmphoursToday = node.getResponseBuffer(17);
        renogyData.dischargeAmphoursToday = node.getResponseBuffer(18);
        renogyData.powerGenerationToday = node.getResponseBuffer(19);
        renogyData.powerConsumptionToday = node.getResponseBuffer(20);
        renogyData.totalNumOperatingDays = node.getResponseBuffer(21);
        renogyData.totalNumBatteryOverDischarges = node.getResponseBuffer(22);
        renogyData.totalNumBatteryFullCharges = node.getResponseBuffer(23);

        renogyData.totalChargingAmphours = Combined(node.getResponseBuffer(25), node.getResponseBuffer(24));
        renogyData.totalDischargingAmphours = Combined(node.getResponseBuffer(27), node.getResponseBuffer(26));
        renogyData.cumulativePowerGeneration = Combined(node.getResponseBuffer(29), node.getResponseBuffer(28));
        renogyData.cumulativePowerConsumption = Combined(node.getResponseBuffer(31), node.getResponseBuffer(30));

        uint16_t rawStatus = node.getResponseBuffer(32);
        renogyData.loadState = rawStatus >> 8;
        renogyData.chargingState = rawStatus & 0xFF;
        renogyData.controllerFaults = Combined(node.getResponseBuffer(34), node.getResponseBuffer(33));
        
        xSemaphoreGive(xMutex);
        return true;
    }
    return false;
}


bool RenogyController::ReadInfoRegisters()
{
    uint8_t result = node.readHoldingRegisters(0x00A, numInfoRegisters);

    if (result != node.ku8MBSuccess)
    {
        HandleModbusError(result);
        return false;
    }

    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
        uint16_t raw0 = node.getResponseBuffer(0);
        renogyInfo.maxSupportedVltage = raw0 >> 8;
        renogyInfo.chargingCurrentRating = raw0 & 0xFF;
        
        uint16_t raw1 = node.getResponseBuffer(1);
        renogyInfo.dischargingCurrentRating = raw1 >> 8;
        renogyInfo.productType = raw1 & 0xFF;

        for (int i = 0; i < 8; i++) {
            uint16_t reg = node.getResponseBuffer(2 + i);
            renogyInfo.productModel[i*2] = reg >> 8;
            renogyInfo.productModel[i*2+1] = reg & 0xFF;
        }
        renogyInfo.productModel[16] = '\0';

        snprintf(renogyInfo.softwareVersion, sizeof(renogyInfo.softwareVersion), "%d.%d", node.getResponseBuffer(10), node.getResponseBuffer(11));
        snprintf(renogyInfo.hardwareVersion, sizeof(renogyInfo.hardwareVersion), "%d.%d", node.getResponseBuffer(12), node.getResponseBuffer(13));
        snprintf(renogyInfo.serialNumber, sizeof(renogyInfo.serialNumber), "%04X%04X", node.getResponseBuffer(14), node.getResponseBuffer(15));

        renogyInfo.modbusAddress = node.getResponseBuffer(16) & 0xFF;
        
        xSemaphoreGive(xMutex);
        return true;
    }
    return false;
}

