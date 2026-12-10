#include "SDLogger.h"
#include <time.h>

SDLogger* SDLogger::GetInstance() {
    static SDLogger instance;
    return &instance;
}

SDLogger::SDLogger() : spi(VSPI) {
    xMutex = xSemaphoreCreateMutex();
}

void SDLogger::Begin() {
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(1000)) == pdTRUE) {
        spi.begin(SD_SCK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
        if (SD.begin(SD_CS_PIN, spi)) {
            isInitialized = true;
            Serial.println("[SD] SD Card initialized successfully.");
        } else {
            isInitialized = false;
            Serial.println("[SD] SD Card mount failed or card not present.");
        }
        xSemaphoreGive(xMutex);
    }
}

bool SDLogger::IsAvailable() {
    return isInitialized;
}

String SDLogger::GetTimestamp() {
    time_t now = time(nullptr);
    struct tm timeinfo;
    if (now > 1600000000 && localtime_r(&now, &timeinfo)) {
        char buf[30];
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &timeinfo);
        return String(buf);
    }
    // Fallback if NTP not yet synced
    return String("[Uptime: ") + String(millis() / 1000) + "s]";
}

void SDLogger::Log(const char* level, const char* msg) {
    String formatted = "[" + GetTimestamp() + "] [" + String(level) + "] " + String(msg);
    Serial.println(formatted);

    if (!isInitialized) return;

    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
        File file = SD.open(logFilePath, FILE_APPEND);
        if (file) {
            file.println(formatted);
            file.close();
        } else {
            Serial.println("[SD] Failed to open log file for appending.");
        }
        xSemaphoreGive(xMutex);
    }
}

void SDLogger::LogInfo(const char* msg) {
    Log("INFO", msg);
}

void SDLogger::LogError(const char* msg) {
    Log("ERROR", msg);
}

String SDLogger::GetRecentLogs(int maxLines) {
    if (!isInitialized) {
        return "SD card not available or not mounted.";
    }

    String result = "";
    if (xSemaphoreTake(xMutex, pdMS_TO_TICKS(1000)) == pdTRUE) {
        File file = SD.open(logFilePath, FILE_READ);
        if (!file) {
            xSemaphoreGive(xMutex);
            return "No logs found.";
        }

        // Read lines into a simple ring buffer or collect last N lines
        const int MAX_BUFFER = 50;
        if (maxLines > MAX_BUFFER) maxLines = MAX_BUFFER;
        String lines[MAX_BUFFER];
        int count = 0;

        while (file.available()) {
            String line = file.readStringUntil('\n');
            line.trim();
            if (line.length() > 0) {
                lines[count % maxLines] = line;
                count++;
            }
        }
        file.close();

        int start = 0;
        int numToShow = count;
        if (count > maxLines) {
            start = count % maxLines;
            numToShow = maxLines;
        }

        for (int i = 0; i < numToShow; i++) {
            int idx = (start + i) % maxLines;
            result += lines[idx] + "\n";
        }

        xSemaphoreGive(xMutex);
    }
    return result;
}
