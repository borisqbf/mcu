#ifndef LCDREPORTER_H
#define LCDREPORTER_H

#include <LiquidCrystal_I2C.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "Config.h"

class LCDReporter {
public:
    static LCDReporter* GetInstance();
    void Begin();
    
    void ShowStatus(const char* line1, const char* line2 = nullptr);
    void ShowData(float voltage, float current);
    void ShowError(const char* error);

private:
    LCDReporter();
    LiquidCrystal_I2C lcd;
    SemaphoreHandle_t xMutex;
};

#endif
