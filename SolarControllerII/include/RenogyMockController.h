#ifndef RENOGYMOCKCONTROLLER_H
#define RENOGYMOCKCONTROLLER_H

#include "IRenogyController.h"
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

class RenogyMockController : public IRenogyController {
public:
    static RenogyMockController* GetInstance();

    void Begin() override;
    bool Poll() override;

    float GetBatteryVoltage() override;
    float GetBatteryChargingCurrent() override;
    RenogyData GetData() override;
    RenogyInfo GetInfo() override;
    bool IsEmulator() const override { return true; }

    // Manual overrides for the /debug Web UI
    void SetBatteryVoltage(float v);
    void SetBatteryChargingCurrent(float a);
    void SetPanelVoltage(float v);
    void SetPanelPower(uint16_t w);
    void SetBatterySoc(uint8_t soc);
    void SetFault(uint32_t fault);

private:
    RenogyMockController();

    RenogyData mockData;
    RenogyInfo mockInfo;
    SemaphoreHandle_t xMutex;
    bool manualOverride = false;
};

#endif
