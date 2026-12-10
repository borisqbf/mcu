#ifndef RENOGYINFO_H
#define RENOGYINFO_H

#include <stdint.h>
#include <Arduino.h>

class RenogyInfo
{
public:
    uint8_t maxSupportedVltage = 0;       
    uint8_t chargingCurrentRating = 0;    
    uint8_t dischargingCurrentRating = 0; 
    uint8_t productType = 0;
    char productModel[17] = {0};
    char softwareVersion[11] = {0};
    char hardwareVersion[11] = {0};
    char serialNumber[11] = {0};
    uint8_t modbusAddress = 0;

    String toJSON();
};

#endif
