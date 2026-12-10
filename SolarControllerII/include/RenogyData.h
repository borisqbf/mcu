#ifndef RENOGYDATA_H
#define RENOGYDATA_H

#include <stdint.h>
#include <Arduino.h>

class RenogyData
{
public:
    float batteryVoltage = 0;          
    float batteryChargingCurrent = 0;  
    float panelVoltage = 0;            
    float panelCurrent = 0;            
    uint8_t batteryCapacitySoc = 0;    
    uint8_t batteryTemperature = 0;    
    uint8_t controllerTemperature = 0; 
    uint16_t panelPower = 0;
    float loadVoltage = 0;                     
    float loadCurrent = 0;                     
    uint16_t loadPower = 0;                     
    float minBatteryVoltageToday = 0;          
    float maxBatteryVoltageToday = 0;          
    float maxChargingCurrentToday = 0;         
    float maxDischargingCurrentToday = 0;      
    uint16_t maxChargePowerToday = 0;           
    uint16_t maxDischargePowerToday = 0;        
    uint16_t chargeAmphoursToday = 0;           
    uint16_t dischargeAmphoursToday = 0;        
    uint16_t powerGenerationToday = 0;          
    uint16_t powerConsumptionToday = 0;         
    uint16_t totalNumOperatingDays = 0;         
    uint16_t totalNumBatteryOverDischarges = 0; 
    uint16_t totalNumBatteryFullCharges = 0;    
    uint32_t totalChargingAmphours = 0;        
    uint32_t totalDischargingAmphours = 0;     
    uint32_t cumulativePowerGeneration = 0;    
    uint32_t cumulativePowerConsumption = 0;   
    uint8_t loadState = 0;                     
    uint8_t chargingState = 0;
    uint32_t controllerFaults = 0;

    String toJSON();
};

#endif
