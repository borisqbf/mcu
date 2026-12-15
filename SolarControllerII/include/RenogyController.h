#ifndef RENOGYCONTROLLER_H
#define RENOGYCONTROLLER_H

#include <stdint.h>
#include <ModbusMaster.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "IRenogyController.h"
#include "Config.h"

class RenogyController : public IRenogyController
{
public:
    static RenogyController *GetInstance();
    
    void Begin() override;
    bool Poll() override;
    
    // Thread-safe data access
    float GetBatteryVoltage() override;
    float GetBatteryChargingCurrent() override;
    RenogyData GetData() override;
    RenogyInfo GetInfo() override;
    bool IsEmulator() const override { return false; }
    
    void HandleModbusError(uint8_t errorCode);

private:
    RenogyController();
    
    bool ReadInfoRegisters();
    bool ReadDataRegisters();
    uint32_t Combined(uint16_t low, uint16_t high);
   
    RenogyInfo renogyInfo;
    bool infoRead = false;
    RenogyData renogyData;
    ModbusMaster node;
    
    SemaphoreHandle_t xMutex;
    
    const uint32_t numDataRegisters = 35;
    const uint32_t numInfoRegisters = 17;
    const uint8_t modbusAddress = 255;
};

#endif

