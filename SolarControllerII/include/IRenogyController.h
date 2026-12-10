#ifndef IRENOGYCONTROLLER_H
#define IRENOGYCONTROLLER_H

#include <Arduino.h>
#include "RenogyData.h"
#include "RenogyInfo.h"

class IRenogyController {
public:
    virtual ~IRenogyController() = default;
    
    virtual void Begin() = 0;
    virtual bool Poll() = 0;
    
    virtual float GetBatteryVoltage() = 0;
    virtual float GetBatteryChargingCurrent() = 0;
    
    virtual RenogyData GetData() = 0;
    virtual RenogyInfo GetInfo() = 0;
    
    virtual bool IsEmulator() const = 0;
};

#endif
