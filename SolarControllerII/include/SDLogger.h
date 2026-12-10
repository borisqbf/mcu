#ifndef SDLOGGER_H
#define SDLOGGER_H

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "Config.h"

class SDLogger {
public:
    static SDLogger* GetInstance();

    void Begin();
    bool IsAvailable();

    void Log(const char* level, const char* msg);
    void LogInfo(const char* msg);
    void LogError(const char* msg);

    String GetRecentLogs(int maxLines = 25);

private:
    SDLogger();
    String GetTimestamp();

    bool isInitialized = false;
    SPIClass spi;
    SemaphoreHandle_t xMutex;
    const char* logFilePath = "/solar_log.txt";
};

#endif
